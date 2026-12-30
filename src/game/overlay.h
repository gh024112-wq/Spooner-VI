// The Canvas over the host's overlay. Where it has no rounded shapes, fonts or blur, plain ones: the menu stays usable.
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
    bool asked_ = false, shapes_ = true, clips_ = true, ownFonts_ = true, measures_ = true, blurs_ = true;
};

}  // namespace sv
