#pragma once
#include <QWidget>
#include <QList>
#include "common.h"
#include "MkPanelJobQueue.h"
#include "MkVideoPlayer.h"
#include "MkPresetManager.h"


class QTreeWidget;
class QJsonObject;
class QComboBox;

class MkPanelProps : public QWidget {
  Q_OBJECT
public:
  MkPanelProps(QWidget* parent = nullptr);
  void loadFile(const QString& path);
  void exportTranscode(MkPanelJobQueue* queue, const MkVideoTrimRange trimRange);

private:
  QString m_currentPath;
  MkOutputSettings m_output;
  MkPresetManager m_presetman;
  QLabel* m_title = nullptr;
  QComboBox* m_selPreset = nullptr;
  QTreeWidget* m_propsTree = nullptr;
  QWidget* m_outputItem = nullptr;

  void populateData(const QJsonObject& root);
  void populateOutputTab();
};
