// Draws the menu: a dark panel with one list down it, sliding from page to page.
#pragma once
#include "ui/canvas.h"
#include "ui/menu.h"

namespace sv {

struct Accent { const char* name; uint32_t rgb; };
inline constexpr Accent kAccents[] = {{"Vice pink", 0xFF4F9A}, {"Ocean", 0x2FA8FF}, {"Sunset", 0xFF8A3D}, {"Palm", 0x35C98A},
                                      {"Violet", 0x9B6BFF}, {"Gold", 0xF2B632}, {"Ruby", 0xF0445A}, {"Silver", 0xB9C2CF}};

class View {
public:
    // Draws MENU as it is NOW (seconds). BUSY is the job running, "" for none. FALSE when nothing is left to draw.
    bool draw(Canvas& c, const Menu& menu, const Settings& s, double now, const std::string& busy);

private:
    void row(Canvas& c, const Item& it, float x, float y, float w, float h, bool selected, float alpha, const Settings& s);
    float shown_ = 0;       // 0 closed, 1 open
    float slide_ = 1;       // 0 a page change begins, 1 it is over
    float cursorY_ = 0;     // the highlight, in rows
    float scroll_ = 0;      // the first row, in rows
    int moves_ = 0;
    double last_ = 0;
};

}  // namespace sv
