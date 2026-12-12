#pragma once
#include <QWidget>
#include "MkJobFFmpeg.h"

class QListWidget;
class QListWidgetItem;
class QLabel;
class QProgressBar;
class QPlainTextEdit;

// TODO: separate the logic of the queue to its own MkJobQueue class instead of this?

class MkPanelJobQueue : public QWidget {
  Q_OBJECT
public:
  MkPanelJobQueue(QWidget* parent = nullptr);
  MkJobFFmpeg* enqueue(const MkJobFFmpeg::Spec& spec);

private:
  QList<MkJobFFmpeg*> m_jobs;
  QList<QListWidgetItem*> m_items;
  QListWidget* m_joblist = nullptr;

  QLabel* m_status = nullptr;
  QProgressBar* m_progress = nullptr;
  QPlainTextEdit* m_details = nullptr;

  MkJobFFmpeg* m_running = nullptr;
  MkJobFFmpeg* m_selected = nullptr;

  void scheduler();
  void cancelJob();
  void clearJobs();
  void refreshJobs();
  void showSelected(int row);
};
