#include "game/overlay.h"

#include "game/game.h"

namespace sv {
namespace {
// The game's window: the largest visible one of this process.
BOOL CALLBACK largest(HWND w, LPARAM p) {
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    RECT r;
    if (pid != GetCurrentProcessId() || !IsWindowVisible(w) || !GetClientRect(w, &r)) return TRUE;
    RECT& best = *reinterpret_cast<RECT*>(p);
    if (static_cast<LONGLONG>(r.right) * r.bottom > static_cast<LONGLONG>(best.right) * best.bottom) best = r;
    return TRUE;
}
}  // namespace

void Overlay::begin() {
    const unsigned long long now = GetTickCount64();
    if (!measured_ || now - measured_ > 1000) {
        measured_ = now;
        RECT r{};
        EnumWindows(largest, reinterpret_cast<LPARAM>(&r));
        if (r.right > 100 && r.bottom > 100) aspect_ = static_cast<float>(r.right) / static_cast<float>(r.bottom);
    }
    if (asked_) return;
    asked_ = true;
    auto has = [](const char* call) { return host().feature(call) != FeatureMissing; };
    shapes_ = has("drawGradient"), blurs_ = has("drawBlur"), clips_ = has("clipBegin") && has("clipEnd");
    ownFonts_ = has("drawTextFont") && has("createFont"), measures_ = has("getTextWidthFont");
    if (!ownFonts_) return;
    auto font = [](std::initializer_list<const char*> families, int weight, int fallback) {
        for (const char* f : families)
            if (const int id = host().createFont(f, weight, FALSE); id >= 0) return id;
        return fallback;
    };
    fonts_[0] = font({"Segoe UI Variable Text", "Segoe UI"}, 400, 0);
    fonts_[1] = font({"Segoe UI Variable Text Semibold", "Segoe UI Semibold", "Segoe UI"}, 600, 0);
    fonts_[2] = font({"Bahnschrift", "Segoe UI Black"}, 700, 3);
}

void Overlay::rect(float x, float y, float w, float h, uint32_t c, float radius) {
    if (w <= 0 || h <= 0) return;
    if (radius > 0 && shapes_) host().drawGradient(x / aspect_, y, w / aspect_, h, c, c, 0, radius, 0);
    else host().drawRect(x / aspect_, y, w / aspect_, h, c);
}
void Overlay::fade(float x, float y, float w, float h, uint32_t from, uint32_t to, bool across, float radius) {
    if (w <= 0 || h <= 0) return;
    if (shapes_) host().drawGradient(x / aspect_, y, w / aspect_, h, from, to, across, radius, 0);
    else host().drawRect(x / aspect_, y, w / aspect_, h, from);
}
void Overlay::outline(float x, float y, float w, float h, uint32_t c, float radius, float line) {
    if (w > 0 && h > 0 && shapes_) host().drawGradient(x / aspect_, y, w / aspect_, h, c, c, 0, radius, line);
}
void Overlay::blur(float x, float y, float w, float h, float strength) {
    if (w > 0 && h > 0 && strength > 0 && blurs_) host().drawBlur(x / aspect_, y, w / aspect_, h, strength, 0);
}
void Overlay::text(const std::string& s, float x, float y, float size, uint32_t c, int align, Font f) {
    if (s.empty() || !(c & 0xFF)) return;
    if (!ownFonts_) return host().drawText(s.c_str(), x / aspect_, y, size, c, align);
    host().drawTextFont(s.c_str(), x / aspect_, y, size, c, align, fonts_[static_cast<int>(f)]);
}
float Overlay::textWidth(const std::string& s, float size, Font f) {
    if (!measures_) return static_cast<float>(s.size()) * size * 0.5f;  // about right for a plain font
    return s.empty() ? 0 : host().getTextWidthFont(s.c_str(), size, fonts_[static_cast<int>(f)]) * aspect_;
}
void Overlay::clip(float x, float y, float w, float h) {
    if (clips_) host().clipBegin(x / aspect_, y, w / aspect_, h);
}
void Overlay::unclip() {
    if (clips_) host().clipEnd();
}

}  // namespace sv
