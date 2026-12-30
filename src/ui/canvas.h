// What the menu draws with. Lengths are fractions of the window's HEIGHT in both directions, so shapes keep their form
// on any screen; x runs from 0 to aspect().
#pragma once
#include <cstdint>
#include <string>

namespace sv {

enum class Font { Regular, Bold, Title };

class Canvas {
public:
    virtual ~Canvas() = default;
    virtual float aspect() const = 0;
    virtual void rect(float x, float y, float w, float h, uint32_t rgba, float radius = 0) = 0;
    virtual void fade(float x, float y, float w, float h, uint32_t from, uint32_t to, bool across, float radius = 0) = 0;
    virtual void outline(float x, float y, float w, float h, uint32_t rgba, float radius, float line) = 0;
    virtual void blur(float x, float y, float w, float h, float strength) = 0;
    // ALIGN 0 left, 1 middle, 2 right. Y is the top of the text.
    virtual void text(const std::string& s, float x, float y, float size, uint32_t rgba, int align = 0, Font font = Font::Regular) = 0;
    virtual float textWidth(const std::string& s, float size, Font font = Font::Regular) = 0;
    virtual void clip(float x, float y, float w, float h) = 0;
    virtual void unclip() = 0;
};

}  // namespace sv
