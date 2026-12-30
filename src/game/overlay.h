// The Canvas over ViceHook's overlay.
#pragma once
#include "ui/canvas.h"

namespace sv {

class Overlay : public Canvas {
public:
    void begin();  // once a frame: the window's shape
    float aspect() const override { return aspect_; }
    void rect(float x, float y, float w, float h, uint32_t rgba, float radius) override;
    void fade(float x, float y, float w, float h, uint32_t from, uint32_t to, bool across, float radius) override;
    void outline(float x, float y, float w, float h, uint32_t rgba, float radius, float line) override;
    void blur(float x, float y, float w, float h, float strength) override;
    void text(const std::string& s, float x, float y, float size, uint32_t rgba, int align, Font font) override;
    float textWidth(const std::string& s, float size, Font font) override;
    void clip(float x, float y, float w, float h) override;
    void unclip() override;

private:
    float aspect_ = 16.f / 9.f;
    unsigned long long measured_ = 0;
    int fonts_[3] = {-1, -1, -1};
};

}  // namespace sv
