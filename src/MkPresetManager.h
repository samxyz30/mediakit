#pragma once
#include <QList>
#include "common.h"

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


struct MkOutputPreset {
  QString name;
  MkOutputSettings settings;
};


class MkPresetManager {
public:
  QList<MkOutputPreset> m_presets;
  MkPresetManager();
  QJsonArray jsonSerialize() const;
};



// TODO: replace this with loading them from MkPresetManager.
static const QList<MkOutputPreset> MK_PRESETS_BUILTIN = {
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
