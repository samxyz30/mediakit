#pragma once
#include <QWidget>
#include <QList>
#include "common.h"
#include "MkPanelJobQueue.h"
#include "MkVideoPlayer.h"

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
};

struct MkOutputAudioSettings {
  bool enabled = true;
  QString codec = "copy";
  int bitrate = 128;
  int sampleRate = -1;
  // TODO: gain, mixdown
};

struct MkOutputSettings {
  QString container = "mp4";
  MkOutputVideoSettings video;
  MkOutputAudioSettings audio;
  QString ffargs = "";
};


// presets
// (1) TODO: store this in json or something so people can make their own. this will become pretty important
struct MkOutputPreset {
  QString name;
  MkOutputSettings settings;
};

static const QList<MkOutputPreset> MK_BUILTIN_PRESETS = {
  {"H.264 Fast 30fps", MkOutputSettings{
    "mp4",
    MkOutputVideoSettings{true, "libx264", true, 24, 0, 30.0},
    MkOutputAudioSettings{true, "aac", 128, 48000},
  }},
  {"H.264 Small File", MkOutputSettings{
    "mp4",
    MkOutputVideoSettings{true, "libx264", false, 30, 2200, -1.0},
    MkOutputAudioSettings{true, "aac", 96, 48000},
  }},
  {"AV1 Fast 30fps", MkOutputSettings{
    "mp4",
    MkOutputVideoSettings{true, "libsvtav1", true, 36, 0, 30.0},
    MkOutputAudioSettings{true, "libopus", 96, 48000},
  }},

  {"Copy streams", MkOutputSettings{
    "mp4",
    MkOutputVideoSettings{true, "copy", true, 1, 1, -1.0},
    MkOutputAudioSettings{true, "copy", 128, -1},
  }},


  {"Audio: WAV 16-bit", MkOutputSettings{
    "wav",
    MkOutputVideoSettings{false},
    MkOutputAudioSettings{true, "pcm_s16le", 0, -1},
  }},
  {"Audio: WAV 16-bit 44100Hz", MkOutputSettings{
    "wav",
    MkOutputVideoSettings{false},
    MkOutputAudioSettings{true, "pcm_s16le", 0, 44100},
  }},
  {"Audio: WAV 16-bit 48000Hz", MkOutputSettings{
    "wav",
    MkOutputVideoSettings{false},
    MkOutputAudioSettings{true, "pcm_s16le", 0, 48000},
  }},
  {"Audio: WAV float", MkOutputSettings{
    "wav",
    MkOutputVideoSettings{false},
    MkOutputAudioSettings{true, "pcm_f32le", 0, -1},
  }},
  {"Audio: FLAC", MkOutputSettings{
    "flac",
    MkOutputVideoSettings{false},
    MkOutputAudioSettings{true, "flac", 0, -1},
  }},

  {"Audio: Opus 96kbps", MkOutputSettings{
    "opus",
    MkOutputVideoSettings{false},
    MkOutputAudioSettings{true, "libopus", 96, 48000},
  }},
  {"Audio: MP3 320kbps", MkOutputSettings{
    "mp3",
    MkOutputVideoSettings{false},
    MkOutputAudioSettings{true, "libmp3lame", 320, 44100},
  }},
};

/*
// (1) TODO: something like this maybe?
#include <QJsonObject>
#include <QJsonArray>
class MkPresetManager {
public:
  QList<MkOutputPreset> m_presets;
  MkPresetManager() {

  }

  QJsonArray saveJson() const {
    QJsonArray result;
    for (const auto p : m_presets) {
      QJsonObject obj;
      auto s = &p.settings;
      obj["container"] = s->container;
      obj["ffargs"] = s->ffargs;
      obj["video_enabled"] = s->video.enabled;
      obj["video_codec"]   = s->video.codec;
      obj["video_useCrfRate"] = s->video.useCrfRate;
      obj["video_crf"] = s->video.crf;
      obj["video_bitrate"] = s->video.bitrate;
      obj["video_fps"] = s->video.fps;
      obj["audio_enabled"] = s->audio.enabled;
      obj["audio_codec"] = s->audio.codec;
      obj["audio_bitrate"] = s->audio.bitrate;
      obj["audio_sampleRate"] = s->audio.sampleRate;
      
      QJsonObject frontfacing;
      frontfacing["name"] = p.name;
      frontfacing["settings"] = obj;
      result.append(frontfacing);
    }
    qDebug() << "SAVED JSON" << result;
    return result;
  }
};
*/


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
  QLabel* m_title = nullptr;
  QComboBox* m_preset = nullptr;
  QTreeWidget* m_tree = nullptr;
  QWidget* m_outputItem = nullptr;

  void populateData(const QJsonObject& root);
  void populateOutputTab();
};
