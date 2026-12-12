#pragma once
#include <QMainWindow>

class MkVideoPlayer;
class QDockWidget;

class MkMainWindow : public QMainWindow {
public:
  MkMainWindow();
private:
  void closeEvent(QCloseEvent* evt) override;
  MkVideoPlayer* m_player = nullptr;
  QDockWidget* makeDock(const QString& title, const QString& objName, QWidget* content);
};
