#include "MkJobFFmpeg.h"
#include <QApplication>

MkJobFFmpeg::MkJobFFmpeg(Spec spec, QObject* parent)
  : QObject(parent), m_spec(std::move(spec)) {
    m_proc = new QProcess(this);

    connect(m_proc, &QProcess::readyReadStandardOutput, this, &MkJobFFmpeg::onreadStdout);
    connect(m_proc, &QProcess::readyReadStandardError, this, &MkJobFFmpeg::onreadStderr);
    connect(m_proc, &QProcess::finished, this, &MkJobFFmpeg::onprocessFinished);
    
    connect(m_proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
      if (err != QProcess::FailedToStart) return;
      doLog(QString("failed to start: %1").arg(m_proc->errorString()));
      doFinish(m_finishCancel ? Status::Cancelled : Status::Failed);
    });
}


void MkJobFFmpeg::start() {
  if (m_stat != Status::Queued) return;
  setStatus(Status::Running);
  doLog("starting: " + m_spec.exec + " " + m_spec.args.join(' '));

  m_proc->setProgram(m_spec.exec);
  m_proc->setArguments(m_spec.args);
  m_proc->start();
}

void MkJobFFmpeg::cancel() {
  if (m_stat == Status::Queued) {
    doFinish(Status::Cancelled);
  } else {
    m_finishCancel = true;
    m_proc->close();
  }
}


// private
void MkJobFFmpeg::setStatus(Status status) {
  if (m_stat == status) return;
  m_stat = status;
  emit changeStatus(m_stat);
}

void MkJobFFmpeg::doFinish(Status status) {
  setStatus(status);
  emit finished();
}

void MkJobFFmpeg::setProgress(float v) {
  v = qBound(0.0f, v, 100.0f);
  m_progress = v;
  emit changeProgress(m_progress);
}

void MkJobFFmpeg::doLog(const QString& line) {
  m_logs.append(line);
  emit addedLog(line);
}



// events
void MkJobFFmpeg::onreadStdout() {
  m_tempbuf += QString::fromUtf8(m_proc->readAllStandardOutput());
  const QStringList lines = m_tempbuf.split('\n');
  m_tempbuf = lines.isEmpty() ? QString() : lines.last();

  for (int i=0; i+1<lines.size(); ++i) {
    auto line = lines[i].trimmed();

    // parsing the timestamp to set progress
    if (line.startsWith("out_time_us=")) {
      bool ok = false;
      const qint64 micro = line.mid(QString("out_time_us=").size()).toLongLong(&ok);
      if (ok && m_spec.assumedLengthMs > 0) {
        const qint64 ms = micro/1000;
        const float percent = ms * 100.0 / m_spec.assumedLengthMs;
        setProgress(qMin(percent, 99.0f));
      }
    }
  }
}

void MkJobFFmpeg::onreadStderr() {
  const QString out = QString::fromUtf8(m_proc->readAllStandardError()).trimmed();
  if (!out.isEmpty()) doLog(out);
}

void MkJobFFmpeg::onprocessFinished(int code, QProcess::ExitStatus stat) {
  if (m_finishCancel) {
    doFinish(Status::Cancelled);
  } else if (stat == QProcess::NormalExit && code == 0) {
    setProgress(100.f);
    doFinish(Status::Completed);
  } else {
    doLog(QString("ffmpeg failed with code %1").arg(code));
    doFinish(Status::Failed);
  }

  // make a noise
  QApplication::beep();
}
