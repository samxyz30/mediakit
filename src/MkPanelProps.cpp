#include "MkPanelProps.h"
#include <QLabel>
#include <QVBoxLayout>
#include <QFileInfo>
#include <QTreeWidget>
#include <QMessageBox>
#include <QFileDialog>
#include <QTabWidget>
#include <QScrollArea>
#include <QComboBox>

#include <QProcess>
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonObject>
#include <QJsonArray>

#include "common.h"
#include "MkPanelJobQueue.h"
#include "MkVideoPlayer.h"


MkPanelProps::MkPanelProps(QWidget* parent) : QWidget(parent) {
  auto layout = new QVBoxLayout(this);
  m_title = new QLabel("no media selected");
  m_title->setWordWrap(true);
  layout->addWidget(m_title);

  auto& presets = m_presetman.presets();
  m_selPreset = new QComboBox;
  for (const auto& p : presets) m_selPreset->addItem(p.name);
  layout->addWidget(m_selPreset);

  connect(m_selPreset, &QComboBox::currentIndexChanged, this, [this, presets](int idx) {
    if (m_outputItem == nullptr || idx >= presets.size()) return;
    m_output = presets[idx].settings;
    populateOutputTab();
  });


  auto tabs = new QTabWidget(this);

  m_propsTree = new QTreeWidget(this);
  m_propsTree->setColumnCount(2);
  m_propsTree->setHeaderLabels({"property", "value"});
  m_propsTree->setAlternatingRowColors(true);
  m_propsTree->setColumnWidth(0, 200);
  tabs->addTab(m_propsTree, "properties");

  // this seems to work for now, but the background color did change to be darker. meaning i'm probably doing something wrong.
  // TODO fix
  auto wrap = new QScrollArea();
  wrap->setWidgetResizable(true);
  m_outputItem = new QWidget();
  wrap->setWidget(m_outputItem);
  tabs->addTab(wrap, "output");
  
  layout->addWidget(tabs, 1);
}

void MkPanelProps::loadFile(const QString& path) {
  m_currentPath = QFileInfo(path).absoluteFilePath();
  m_propsTree->clear();

  QFileInfo info(m_currentPath);
  m_title->setText(
    QString("%1 (%2)").arg(info.fileName(), Mk::fmtSize(info.size()))
  );

  auto file = new QTreeWidgetItem(m_propsTree, {"file", ""});
  new QTreeWidgetItem(file, {"name", info.fileName()});
  new QTreeWidgetItem(file, {"path", info.absoluteFilePath()});
  new QTreeWidgetItem(file, {"size", Mk::fmtSize(info.size())});
  file->setExpanded(true);

  auto stat = new QTreeWidgetItem(m_propsTree, {"stat", ""});
  new QTreeWidgetItem(stat, {"wait", "probing..."});
  stat->setExpanded(true);


  // its probing time
  auto process = new QProcess(this);
  connect(process, &QProcess::finished, this, [this, process, stat](int code, QProcess::ExitStatus status) {
    const auto sout = process->readAllStandardOutput();
    const auto serr = process->readAllStandardError();
    if (status != QProcess::NormalExit || code != 0) {
      stat->child(0)->setText(1, "ffprobe failed!");
      return;
    }

    QJsonParseError jsonErr;
    const auto jsonDoc = QJsonDocument::fromJson(sout, &jsonErr);
    if (jsonErr.error != QJsonParseError::NoError || !jsonDoc.isObject()) {
      stat->child(0)->setText(1, "ffprobe returned invalid json!");
      return;
    }

    delete stat;
    //m_probedata = jsonDoc.object();
    populateData(jsonDoc.object());
  });

  connect(process, &QProcess::errorOccurred, this, [this, process, stat](QProcess::ProcessError err) {
    if (err != QProcess::FailedToStart) return;
    stat->child(0)->setText(1, "could not run ffprobe: " + process->errorString());
  });

  const auto ffprobe = Mk::findTool("ffprobe");
  process->start(ffprobe, {
    "-v", "error",
    "-show_format", "-show_streams",
    "-of", "json",
    m_currentPath
  });
}


// TODO: maybe it makes more sense for this to be in PropsPanelOutput.cpp
void MkPanelProps::exportTranscode(MkPanelJobQueue* queue, const MkVideoTrimRange trimRange) {
  if (m_currentPath.isEmpty()) {
    QMessageBox::warning(this, "export", "no file selected");
    return;
  }

  QFileInfo info(m_currentPath);
  //const QString defaultName = info.completeBaseName() + "_encode." + info.completeSuffix();
  const QString defaultName = info.completeBaseName() + "_encode." + m_output.container;
  const QString outFile = QFileDialog::getSaveFileName(
    this,
    "export transcoded file", info.absolutePath() + "/" + defaultName,
    "All files (*)"
  );
  if (outFile.isEmpty()) return;


  const auto duration_sec = trimRange.end - trimRange.start;
  MkJobFFmpeg::Spec spec;
  spec.name = QFileInfo(outFile).fileName();
  spec.infile = m_currentPath;
  spec.outfile = outFile;
  spec.exec = Mk::findTool("ffmpeg");
  spec.assumedLengthMs = duration_sec * 1000.0;
  spec.args = {
    "-hide_banner", "-y",
    "-progress", "pipe:1",
  };


  // trim range
  if (trimRange.start > 0.0) {
    spec.args.append({"-ss", QString::number(trimRange.start, 'f', 3)});
  }
  spec.args.append({"-t", QString::number(duration_sec, 'f', 3)});

  
  spec.args.append({"-i", m_currentPath});

  // encoder output options
  if (!m_output.video.enabled) {
    spec.args.push_back("-vn");
  } else {
    const auto& v = m_output.video;
    spec.args.append({"-c:v", v.codec});
    if (v.codec != "copy") {
      if (v.useCrfRate) {
        spec.args.append({"-crf", QString::number(v.crf)});
      } else {
        spec.args.append({"-b:v", QString("%1k").arg(v.bitrate)});
      }

      // -r is kind of problematic with audio streams. -vf fps= is generally a better choice.
      if (v.fps > 0.0) {
        spec.args.append({"-vf", QString("fps=%1").arg(v.fps)});
      }

      // TODO: resolution via -vf scale=w:h
      // TODO: preset settings like ultrafast, veryfast, fast...
    }
  }

  if (!m_output.audio.enabled) {
    spec.args.push_back("-an");
  } else {
    const auto& a = m_output.audio;
    spec.args.append({"-c:a", a.codec});
    if (a.codec != "copy") {
      if (!a.codec.startsWith("pcm_")) {
        spec.args.append({"-b:a", QString("%1k").arg(a.bitrate)});
      }
      if (a.sampleRate > 0) {
        spec.args.append({"-ar", QString::number(a.sampleRate)});
      }
    }
  }

  // TODO: fix what could happen when there's conflicting arguments and things like that
  spec.args.append(QProcess::splitCommand(m_output.ffargs));

  spec.args.push_back(outFile);
  queue->enqueue(spec);
}




void MkPanelProps::populateData(const QJsonObject& root) {
  auto valueof = [](const QJsonObject& a, const QString& k) -> QString {
    const QJsonValue val = a.value(k);
    if (val.isString()) return val.toString();
    if (val.isDouble()) return QString::number(val.toDouble(), 'g', 10);
    return {};
  };


  const QJsonObject format = root.value("format").toObject();
  
  // TODO: add more fields from the debug below
  qDebug() << "ffprobe result" << root;

  if (!format.isEmpty()) {
    auto sect = new QTreeWidgetItem(m_propsTree, {"format", ""});
    sect->setExpanded(true);

    auto currentDuration = valueof(format, "duration").toDouble() * 1000.0;
    new QTreeWidgetItem(sect, {"duration", Mk::fmtTime(currentDuration)});
    new QTreeWidgetItem(sect, {"container", valueof(format, "format_long_name")});
    new QTreeWidgetItem(sect, {"bitrate", QString("%1 kbps").arg(valueof(format, "bit_rate").toLongLong() / 1000)});
  }

  const QJsonArray streams = root.value("streams").toArray();
  if (!streams.isEmpty()) {
    auto sect = new QTreeWidgetItem(m_propsTree, {"streams", ""});
    sect->setExpanded(true);

    for (const auto& streamV : streams) {
      const auto stream = streamV.toObject();
      const int idx = stream.value("index").toInt(-1);
      const auto s_type = valueof(stream, "codec_type");
      const auto s_codec = valueof(stream, "codec_name");

      auto lbl = QString("#%1 %2 (%3)").arg(idx).arg(s_type, s_codec);
      auto s_item = new QTreeWidgetItem(sect, {lbl, ""});
      s_item->setExpanded(true);

      // TODO: add formatters for fields like framerate, duration...
      const auto tryField = [&](const QString& key, const QString& prettyName) {
        const QString val = valueof(stream, key);
        if (!val.isEmpty()) new QTreeWidgetItem(s_item, {prettyName, val});
      };


      
      if (s_type == "video") {
        tryField("width", "width");
        tryField("height", "height");
        tryField("display_aspect_ratio", "aspect ratio");
        tryField("r_frame_rate", "framerate");
        tryField("avg_frame_rate", "averaged framerate");
        tryField("pix_fmt", "pixel format");
        tryField("color_space", "color space");
      }
      
      if (s_type == "audio") {
        tryField("channel_layout", "channel type");
        tryField("channels", "channels");
        tryField("sample_rate", "sample rate");
        tryField("sample_fmt", "sample format");
      }
      
      tryField("codec_long_name", "codec long name");
      tryField("duration", "duration");
      tryField("profile", "profile");
      tryField("bit_rate", "bitrate");
      tryField("nb_frames", "number of frames");
    }
  }

  m_output = m_presetman.find(m_selPreset->currentIndex()).settings;
  populateOutputTab();
}
