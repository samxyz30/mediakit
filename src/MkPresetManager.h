#pragma once
#include <QList>
#include "common.h"
#include <QJsonObject>

// HERE: for doubles, -1.0 means same as source
//       for ints, -1 means same as source.
// TODO: replace all with Mk::option and for it to work like that instead of random sentinels.
struct MkOutputVideoSettings {
  bool enabled = true;
  QString codec = "copy";
  bool useCrfRate = true;
  int crf = 23;
  int bitrate = 5000;
  double fps = -1.0;
  // TODO: resolution and scaling

  inline QJsonObject toJson() {
    return {
      {"enabled", enabled},
      {"codec", codec},
      {"useCrfRate", useCrfRate},
      {"crf", crf},
      {"bitrate", bitrate},
      {"fps", fps},
    };
  }
  inline void fromJson(const QJsonObject& o) {
    enabled = o.value("enabled").toBool(enabled);
    codec = o.value("codec").toString(codec);
    useCrfRate = o.value("useCrfRate").toBool(useCrfRate);
    crf = o.value("crf").toInt(crf);
    bitrate = o.value("bitrate").toInt(bitrate);
    fps = o.value("fps").toDouble(fps);
  }
};

struct MkOutputAudioSettings {
  bool enabled = true;
  QString codec = "copy";
  int bitrate = 128;
  int sampleRate = -1;
  // TODO: gain, mixdown

  inline QJsonObject toJson() {
    return {
      {"enabled", enabled},
      {"codec", codec},
      {"bitrate", bitrate},
      {"sampleRate", sampleRate},
    };
  }
  inline void fromJson(const QJsonObject& o) {
    enabled = o.value("enabled").toBool(enabled);
    codec = o.value("codec").toString(codec);
    bitrate = o.value("bitrate").toInt(bitrate);
    sampleRate = o.value("sampleRate").toInt(sampleRate);
  }
};

struct MkOutputSettings {
  QString container = "mp4";
  MkOutputVideoSettings video;
  MkOutputAudioSettings audio;
  QString ffargs = "";

  inline QJsonObject toJson() {
    return {
      {"container", container},
      {"video", video.toJson()},
      {"audio", audio.toJson()},
      {"ffargs", ffargs},
    };
  }
  inline void fromJson(const QJsonObject& o) {
    container = o.value("container").toString(container);

    MkOutputVideoSettings v;
    v.fromJson(o.value("video").toObject());
    video = v;
    MkOutputAudioSettings a;
    a.fromJson(o.value("audio").toObject());
    audio = a;

    ffargs = o.value("ffargs").toString(ffargs);
  }
};


struct MkOutputPreset {
  QString name;
  MkOutputSettings settings;
};


class MkPresetManager {
public:
  MkPresetManager();
  const QList<MkOutputPreset>& presets() const;
  
  bool loadUser();
  bool saveUser() const;
  
  bool add(const MkOutputPreset& p);
  bool remove(const QString& name);
  const MkOutputPreset* find(const QString& name) const;
  const MkOutputPreset find(int index) const;

private:
  QList<MkOutputPreset> m_presets;
  QString m_savepath;
};

