#pragma once
#include <QObject>
#include <QProcess>
#include <QDateTime>

class MkJobFFmpeg : public QObject {
  Q_OBJECT

public:
  enum class Status {
    Queued, Cancelled,
    Running, Completed, Failed,
  };
  Q_ENUM(Status)

  struct Spec {
    QString name;
    QString infile;
    QString outfile;
    QString exec;
    QStringList args;
    // assumed duration, used to calculate progress
    qint64 assumedLengthMs = 0;
  };


  MkJobFFmpeg(Spec spec, QObject* parent = nullptr);

  const Spec& spec() const { return m_spec; }
  Status status() const { return m_stat; }
  float progress() const { return m_progress; }
  QStringList logs() const { return m_logs; }
  QDateTime createdAt() const { return m_createdAt; }


  void start();
  void cancel();

signals:
  void changeStatus(Status status);
  void changeProgress(float percent);
  void addedLog(const QString& line);
  void finished();

private:
  // basic metadata
  Spec m_spec;
  QDateTime m_createdAt = QDateTime::currentDateTime();
  QProcess* m_proc = nullptr;
  Status m_stat = Status::Queued;
  float m_progress = 0.0f;
  
  QStringList m_logs;
  QString m_tempbuf;

  // if the job was manually cancelled by the user instead of failing by some other means
  bool m_finishCancel = false;


  void setStatus(Status status);
  void setProgress(float v);
  void doLog(const QString& line);
  void doFinish(Status status);

private slots:
  void onreadStdout();
  void onreadStderr();
  void onprocessFinished(int code, QProcess::ExitStatus stat);
};
