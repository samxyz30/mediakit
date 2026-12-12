#include "MkVideoPlayer.h"
#include "MkVideoPlayer_Trimmer.h"
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QVideoWidget>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDoubleSpinBox>

#include <QMessageBox>
#include <QProcess>
#include <QFileInfo>
#include <QFileDialog>
#include <QShortcut>

#include "common.h"
#include "MkPanelJobQueue.h"
using Mk::fmtTime;



MkVideoPlayer::MkVideoPlayer(QWidget* parent) : QWidget(parent) {
  m_player = new QMediaPlayer(this);
  m_audioOut = new QAudioOutput(this);
  m_videoOut = new QVideoWidget(this);
  m_player->setAudioOutput(m_audioOut);
  m_player->setVideoOutput(m_videoOut);

  m_btnPlay = new QPushButton("play");
  m_trimmer = new MkVideoTrimmer();
  m_lblTime = new QLabel("00:00 / 00:00");

  auto controls = new QHBoxLayout;
  controls->addWidget(m_btnPlay);
  controls->addWidget(m_lblTime);
  controls->addWidget(m_trimmer, 1);


  // TODO: loop toggle to loop video somewhere here?
  
  auto lblTrim = new QLabel("");
  auto btnTrimStart = new QPushButton("set start");
  auto btnTrimEnd = new QPushButton("set end");

  auto trimControls = new QHBoxLayout;
  trimControls->addWidget(lblTrim, 1);
  trimControls->addWidget(btnTrimStart);
  trimControls->addWidget(btnTrimEnd);


  auto layout = new QVBoxLayout(this);
  layout->setContentsMargins(0,0,0,0);
  layout->addWidget(m_videoOut, 1);
  layout->addLayout(controls);
  layout->addLayout(trimControls);


  connect(m_btnPlay, &QPushButton::clicked, this, [this]() {
    if (m_player->playbackState() == QMediaPlayer::PlayingState) {
      m_player->pause();
      return;
    }
    
    // restart if outside trim range behavior
    const auto pos = m_player->position();
    if (pos < m_trimmer->start() || pos >= m_trimmer->end()) {
      m_player->setPosition(m_trimmer->start());
    }

    m_player->play();
  });

  connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this](QMediaPlayer::PlaybackState s) {
    m_btnPlay->setText(s == QMediaPlayer::PlayingState ? "pause" : "play");
  });


  // set slider range
  connect(m_player, &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
    m_trimmer->setDuration(dur);
    m_trimmer->setEnabled(dur > 0);
    lblTimeUpdate();

    m_trimmer->setRange(0, dur);
  });

  // sync seek with playback
  connect(m_player, &QMediaPlayer::positionChanged, this, [this](qint64 pos) {
    m_trimmer->setPosition(pos);
    lblTimeUpdate();

    // if we go past the end, pause
    if (pos >= m_trimmer->end()) {
      m_player->pause();
    }
  });

  // seek in player
  connect(m_trimmer, &MkVideoTrimmer::playheadMoved, this, [this](qint64 pos) {
    m_player->setPosition(pos);
  });

  

  // trimmer
  connect(m_trimmer, &MkVideoTrimmer::rangeChanged, this, [this, lblTrim](qint64 start, qint64 end) {
    lblTrim->setText(QString("trim %1 - %2, length %3")
                      .arg(fmtTime(start), fmtTime(end), fmtTime(end-start))
    );
  });
  

  connect(btnTrimStart, &QPushButton::clicked, this, [this]() {
    m_trimmer->setRange(m_player->position(), m_trimmer->end());
  });
  connect(btnTrimEnd, &QPushButton::clicked, this, [this]() {
    m_trimmer->setRange(m_trimmer->start(), m_player->position());
  });


  // shortcuts
  connect(new QShortcut(QKeySequence(Qt::Key_I), this), &QShortcut::activated, btnTrimStart, &QPushButton::click);
  connect(new QShortcut(QKeySequence(Qt::Key_O), this), &QShortcut::activated, btnTrimEnd, &QPushButton::click);
  connect(new QShortcut(QKeySequence(Qt::Key_Space), this), &QShortcut::activated, m_btnPlay, &QPushButton::click);
}


void MkVideoPlayer::loadFile(const QString& path) {
  if (path.isEmpty()) return;
  m_currentPath = path;
  m_player->setSource(QUrl::fromLocalFile(path));
  m_player->play();
}

void MkVideoPlayer::lblTimeUpdate() {
  m_lblTime->setText(fmtTime(m_player->position()) + " / " + fmtTime(m_player->duration()));
}



MkVideoTrimRange MkVideoPlayer::getTrimRange() {
  const double start = m_trimmer->start() / 1000.0;
  const double end   = m_trimmer->end() / 1000.0;
  return { start, end };
}


// This really sucks to have here and is basically redundant now given PropsPanel::exportTranscode and output presets can now just
// copy streams. i'll keep this in here for a while though just because. until i decide otherwise.
// TODO think about this
void MkVideoPlayer::exportTrim(MkPanelJobQueue* queue) {
  if (m_currentPath.isEmpty()) {
    QMessageBox::warning(this, "export", "no file selected");
    return;
  }

  const double start = m_trimmer->start() / 1000.0;
  const double end =   m_trimmer->end() / 1000.0;

  if (start < 0 || end <= start || end > m_player->duration()) {
    QMessageBox::warning(this, "export", "invalid trim range");
    return;
  }

  QFileInfo info(m_currentPath);
  const QString defaultName = info.completeBaseName() + "_trimmed." + info.completeSuffix();
  const QString outFile = QFileDialog::getSaveFileName(
    this,
    "export trimmed", info.absolutePath() + "/" + defaultName,
    "All files (*)"
  );

  if (outFile.isEmpty()) return;


  const double duration = end - start;
  MkJobFFmpeg::Spec spec;
  spec.name = QFileInfo(outFile).fileName();
  spec.infile = m_currentPath;
  spec.outfile = outFile;
  spec.exec = Mk::findTool("ffmpeg");
  spec.assumedLengthMs = duration;
  spec.args = {
    "-hide_banner", "-y",
    "-progress", "pipe:1",
    "-nostats",
    "-ss", QString::number(start, 'f', 3),
    "-t", QString::number(duration, 'f', 3),
    "-i", m_currentPath,
    "-map", "0:v?", "-map", "0:a?",
    "-c", "copy",
    outFile
  };

  queue->enqueue(spec);
}
