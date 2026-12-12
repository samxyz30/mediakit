#include "MkMainWindow.h"
#include <QListWidget>
#include <QLabel>
#include <QDockWidget>
#include <QToolBar>
#include <QFileDialog>
#include <QStatusBar>
#include <QMessageBox>
#include <QSettings>

#include "MkVideoPlayer.h"
#include "MkPanelMediaList.h"
#include "MkPanelProps.h"
#include "MkPanelJobQueue.h"
#include "MkSettingsWindow.h"


MkMainWindow::MkMainWindow() {
  QSettings cfg;
  QMainWindow::restoreGeometry(cfg.value("geometry").toByteArray());
  QMainWindow::restoreState(cfg.value("state").toByteArray());

  setWindowTitle("mediakit");
  resize(1280, 720);

  setDockNestingEnabled(true);
  setTabPosition(Qt::AllDockWidgetAreas, QTabWidget::North);

  auto queue =     new MkPanelJobQueue;
  auto mediaList = new MkPanelMediaList;
  auto props =     new MkPanelProps;

  m_player = new MkVideoPlayer(this);
  setCentralWidget(m_player);
  
  addDockWidget(Qt::BottomDockWidgetArea, makeDock("queue", "queueDock", queue));
  addDockWidget(Qt::LeftDockWidgetArea,   makeDock("media list", "mediaListDock", mediaList));
  addDockWidget(Qt::RightDockWidgetArea,  makeDock("properties", "propsDock", props));
  


  auto fileTb = addToolBar("file");
  fileTb->setObjectName("fileTb");
  
  auto openAct = fileTb->addAction("open media");
  connect(openAct, &QAction::triggered, this, [this, mediaList]() {
    const auto paths = QFileDialog::getOpenFileNames(
      this,
      "open media", QString(),
      "video files (*.mp4 *.mkv *.mov *.avi *.webm);;audio files (*.wav *.flac *.mp3 *.ogg *.opus);;all files (*)"
    );

    if (!paths.isEmpty()) mediaList->addFiles(paths);
  });

  connect(mediaList, &MkPanelMediaList::activatedMedia, this, [this, props](const QString& path) {
    m_player->loadFile(path);
    props->loadFile(path);
    statusBar()->showMessage("loaded: " + path);
  });



  auto transcodeAct = fileTb->addAction("transcode");
  connect(transcodeAct, &QAction::triggered, this, [this, props, queue]() {
    const auto range = m_player->getTrimRange();
    props->exportTranscode(queue, range);
  });

  auto trimAct = fileTb->addAction("trim (lossless)");
  trimAct->setToolTip("trims the video losslessly\n\nthis method is fast, however can cause weird sync glitches and issues in certain encodings.\nif you're unsure, use transcode instead.");
  connect(trimAct, &QAction::triggered, this, [this, queue]() {
    m_player->exportTrim(queue);
  });


  auto settingsAct = fileTb->addAction("settings");
  connect(settingsAct, &QAction::triggered, this, [this]() {
    MkSettingsWindow cfg(this);
    cfg.exec();
  });


  statusBar()->showMessage("ready");
}

void MkMainWindow::closeEvent(QCloseEvent* evt) {
  QSettings cfg;
  cfg.setValue("geometry", saveGeometry());
  cfg.setValue("state", saveState());
  QMainWindow::closeEvent(evt);
}


QDockWidget* MkMainWindow::makeDock(const QString& title, const QString& objName, QWidget* content) {
  auto dock = new QDockWidget(title, this);
  dock->setObjectName(objName);
  dock->setWidget(content);
  dock->setAllowedAreas(Qt::AllDockWidgetAreas);
  dock->setFeatures(dock->features() & ~QDockWidget::DockWidgetClosable);
  return dock;
}
