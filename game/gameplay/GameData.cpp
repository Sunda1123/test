#include "GameData.h"

#include "../../third_party/json.hpp"

#include <SDL3/SDL.h>
#include <fstream>

using json = nlohmann::json;

namespace {

RecordData g_records;
SettingsData g_settings;
bool g_loaded = false;

std::string savePath() {
    if (const char* base = SDL_GetBasePath()) return std::string(base) + "save.json";
    return "save.json";
}

void ensureLoaded() {
    if (g_loaded) return;
    g_loaded = true;

    std::ifstream f(savePath());
    if (!f.is_open()) return;

    json j;
    try {
        f >> j;
    } catch (...) {
        return;   // 存档坏了：当没有，别让游戏起不来
    }

    if (j.contains("records") && j["records"].is_object()) {
        const auto& r = j["records"];
        g_records.bestWave = r.value("bestWave", 0);
        g_records.bestKills = r.value("bestKills", 0);
        g_records.victories = r.value("victories", 0);
        g_records.defeats = r.value("defeats", 0);
        g_records.bestTime = r.value("bestTime", 0.f);
    }
    if (j.contains("settings") && j["settings"].is_object()) {
        const auto& s = j["settings"];
        g_settings.fullscreen = s.value("fullscreen", false);
        g_settings.screenShake = s.value("screenShake", true);
        g_settings.showFps = s.value("showFps", false);
        g_settings.volume = s.value("volume", 0.7f);
    }
}

} // namespace

RecordData& records() { ensureLoaded(); return g_records; }
SettingsData& settings() { ensureLoaded(); return g_settings; }

void saveGameData() {
    ensureLoaded();
    json j;
    j["records"] = {
        {"bestWave", g_records.bestWave},
        {"bestKills", g_records.bestKills},
        {"victories", g_records.victories},
        {"defeats", g_records.defeats},
        {"bestTime", g_records.bestTime},
    };
    j["settings"] = {
        {"fullscreen", g_settings.fullscreen},
        {"screenShake", g_settings.screenShake},
        {"showFps", g_settings.showFps},
        {"volume", g_settings.volume},
    };

    std::ofstream f(savePath());
    if (f.is_open()) f << j.dump(2);
}

void saveRecords() { saveGameData(); }
void saveSettings() { saveGameData(); }

void reloadGameData() {
    g_loaded = false;
    g_records = RecordData{};
    g_settings = SettingsData{};
    ensureLoaded();
}
