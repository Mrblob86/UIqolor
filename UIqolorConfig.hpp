#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

// Dependency-free config, saved as JSON at:
// /sdcard/ModData/com.beatgames.beatsaber/Configs/UIqolor.json
namespace UIqolor {

struct Config {
    bool enabled = true;
    bool tintText = false;
    float hue = 200.0f;       // 0..360
    float saturation = 1.0f;  // 0..1
    float brightness = 1.0f;  // 0..1
    float strength = 1.0f;    // 0..1
};

inline Config& cfg() {
    static Config c;
    return c;
}

constexpr const char* CONFIG_DIR = "/sdcard/ModData/com.beatgames.beatsaber/Configs";
constexpr const char* CONFIG_FILE = "/sdcard/ModData/com.beatgames.beatsaber/Configs/UIqolor.json";

inline float Clampf(float v, float lo, float hi) {
    return std::min(hi, std::max(lo, v));
}

inline void HsvToRgb(float h, float s, float v, float& r, float& g, float& b) {
    h = std::fmod(h, 360.0f);
    if (h < 0.0f) h += 360.0f;
    float c = v * s;
    float hp = h / 60.0f;
    float x = c * (1.0f - std::fabs(std::fmod(hp, 2.0f) - 1.0f));
    float m = v - c;
    float r1 = 0.0f, g1 = 0.0f, b1 = 0.0f;
    if (hp < 1.0f) { r1 = c; g1 = x; }
    else if (hp < 2.0f) { r1 = x; g1 = c; }
    else if (hp < 3.0f) { g1 = c; b1 = x; }
    else if (hp < 4.0f) { g1 = x; b1 = c; }
    else if (hp < 5.0f) { r1 = x; b1 = c; }
    else { r1 = c; b1 = x; }
    r = r1 + m;
    g = g1 + m;
    b = b1 + m;
}

inline void SaveConfig() {
    std::error_code ec;
    std::filesystem::create_directories(CONFIG_DIR, ec);

    char buf[384];
    std::snprintf(buf, sizeof(buf),
                  "{\n  \"enabled\": %s,\n  \"tintText\": %s,\n  \"hue\": %.1f,\n  \"saturation\": %.3f,\n  \"brightness\": %.3f,\n  \"strength\": %.3f\n}\n",
                  cfg().enabled ? "true" : "false", cfg().tintText ? "true" : "false",
                  cfg().hue, cfg().saturation, cfg().brightness, cfg().strength);

    std::ofstream out(CONFIG_FILE, std::ios::trunc);
    if (out) out << buf;
}

// Position just after `"key":` (whitespace skipped), or npos.
inline size_t FindValue(const std::string& text, const char* key) {
    std::string needle = std::string("\"") + key + "\"";
    size_t pos = text.find(needle);
    if (pos == std::string::npos) return std::string::npos;
    pos = text.find(':', pos + needle.size());
    if (pos == std::string::npos) return std::string::npos;
    ++pos;
    while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\n' || text[pos] == '\r')) ++pos;
    return pos < text.size() ? pos : std::string::npos;
}

inline void ReadFloat(const std::string& text, const char* key, float& out, float lo, float hi) {
    size_t pos = FindValue(text, key);
    if (pos == std::string::npos) return;
    const char* start = text.c_str() + pos;
    char* end = nullptr;
    float v = std::strtof(start, &end);
    if (end != start) out = Clampf(v, lo, hi);
}

inline void ReadBool(const std::string& text, const char* key, bool& out) {
    size_t pos = FindValue(text, key);
    if (pos == std::string::npos) return;
    if (text.compare(pos, 4, "true") == 0) out = true;
    else if (text.compare(pos, 5, "false") == 0) out = false;
}

inline void LoadConfig() {
    std::ifstream in(CONFIG_FILE);
    if (!in) {
        SaveConfig();
        return;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    std::string text = ss.str();

    ReadBool(text, "enabled", cfg().enabled);
    ReadBool(text, "tintText", cfg().tintText);
    ReadFloat(text, "hue", cfg().hue, 0.0f, 360.0f);
    ReadFloat(text, "saturation", cfg().saturation, 0.0f, 1.0f);
    ReadFloat(text, "brightness", cfg().brightness, 0.0f, 1.0f);
    ReadFloat(text, "strength", cfg().strength, 0.0f, 1.0f);
}

} // namespace UIqolor
