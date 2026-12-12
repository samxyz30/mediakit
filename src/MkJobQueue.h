#pragma once
#include <QObject>
#include <QList>
#include "MkJobFFmpeg.h"

// TODO UNIMPLEMENTED!!!

class MkJobQueue : public QObject {
  Q_OBJECT
public:
  MkJobQueue(QObject* parent = nullptr);
  MkJobFFmpeg* enqueue(const MkJobFFmpeg::Spec& spec);

private:
  QList<MkJobFFmpeg*> m_jobs;
  MkJobFFmpeg* m_running = nullptr;

  void scheduler();
};
