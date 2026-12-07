#pragma once
#include <QString>
#include <QStringList>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QFileInfo>
#include <QDir>

// common reusable utils

namespace Mk {

static QString fmtTime(qint64 ms) {
  const qint64 total = ms/1000;
  const qint64 hrs = total/3600;
  const qint64 mins = (total%3600)/60;
  const qint64 secs = total%60;

  return QString("%1:%2:%3")
    .arg(hrs, 2, 10, QChar('0'))
    .arg(mins, 2, 10, QChar('0'))
    .arg(secs, 2, 10, QChar('0'));
};

static QString fmtSize(qint64 bytes) {
  const QStringList UNITS = {"B","KB","MB","GB","TB"};
  double size = bytes;
  int unit = 0;
  while (size >= 1024.0 && unit < UNITS.size()-1) {
    size /= 1024.0;
    ++unit;
  }

  if (unit == 0) return QString("%1 B").arg(bytes);
  return QString("%1 %2").arg(size, 0, 'f', 2).arg(UNITS[unit]);
};


static QDir appdir() {
  return QDir(QCoreApplication::applicationDirPath());
}

static QString findTool(const QString& name) {
#ifdef _WIN32
  const QString exe = name+".exe";
#else
  const QString exe = name;
#endif

  // prefer bundled exe
  const QString bundled = appdir().filePath("tools/"+exe);
  if (QFileInfo::exists(bundled) && QFileInfo(bundled).isFile()) {
    return QDir::cleanPath(bundled);
  }

  // if all fails, check PATH
  return QStandardPaths::findExecutable(exe);
}



// yes i made my own option type
template<typename T> struct option {
  bool some;
  T value;
  option() : some(false) {}
  option(const T& v) : some(true), value(v) {}

  bool has() const { return some; }
  explicit operator bool() const { return some; }
  T value_or(T fallback) const { return some ? value : fallback; }
};

}
