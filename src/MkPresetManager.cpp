#include "MkPresetManager.h"
#include <QJsonDocument>
#include <QJsonArray>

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


MkPresetManager::MkPresetManager() {
  m_savepath = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/presets.json";
  m_presets = MK_PRESETS_BUILTIN;
  loadUser();
}

const QList<MkOutputPreset>& MkPresetManager::presets() const {
  return m_presets;
}


// load and save to JSON
bool MkPresetManager::loadUser() {
  QFile fp(m_savepath);
  if (!fp.exists()) return true;
  if (!fp.open(QIODevice::ReadOnly)) return false;

  QJsonParseError jsonErr;
  QJsonDocument doc = QJsonDocument::fromJson(fp.readAll(), &jsonErr);
  if (jsonErr.error != QJsonParseError::NoError || !doc.isArray()) return false;

  QList<MkOutputPreset> loaded;
  for (const auto& v : doc.array()) {
    if (!v.isObject()) continue;
    auto o = v.toObject();
    auto name = o.value("name").toString();
    MkOutputSettings s;
    s.fromJson(o.value("settings").toObject());
    loaded.append({ name, s });
  }

  m_presets.append(loaded);
  return true;
}

bool MkPresetManager::saveUser() const {
  QFileInfo info(m_savepath);
  if (!QDir().mkpath(info.absolutePath())) return false;
  QFile fp(m_savepath);
  if (!fp.open(QIODevice::WriteOnly)) return false;

  QJsonArray data;
  for (auto p : m_presets) {
    QJsonObject o;
    o["name"] = p.name;
    o["settings"] = p.settings.toJson();
    data.append(o);
  }

  QJsonDocument doc(data);
  if (fp.write(doc.toJson(QJsonDocument::Indented)) < 0) return false;
  fp.close();
  return true;
}


// CRUD stuff
bool MkPresetManager::add(const MkOutputPreset& p) {
  if (p.name.trimmed().isEmpty()) return false;
  if (find(p.name)) return false; // already exists
  m_presets.append(p);

  saveUser();
  return true;
}

bool MkPresetManager::remove(const QString& name) {
  int idx = -1;
  for (int i=0; i<m_presets.size(); ++i) {
    if (m_presets[i].name == name) { idx = i; break; }
  }
  if (idx<0) return false;

  auto old = m_presets.takeAt(idx);
  saveUser();
  return true;
}

const MkOutputPreset* MkPresetManager::find(const QString& name) const {
  for (const auto& p : m_presets) {
    if (p.name == name) return &p;
  }
  return nullptr;
}

const MkOutputPreset MkPresetManager::find(int index) const {
  return m_presets[index];
}
