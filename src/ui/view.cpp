#include "ui/view.h"

#include <algorithm>
#include <cmath>

#include "core/text.h"

namespace sv {
namespace {

constexpr int kRows = 11;
constexpr uint32_t kPanel = 0x0E1116, kHeader = 0x151A21, kText = 0xE9EDF2, kDim = 0x8D97A5, kLine = 0x262D37;

uint32_t rgba(uint32_t rgb, float a) { return rgb << 8 | static_cast<uint32_t>(std::clamp(a, 0.f, 1.f) * 255.f + 0.5f); }
float approach(float from, float to, float dt, float speed) { return to + (from - to) * std::exp(-dt * speed); }

// S cut with "..." to fit W.
std::string fit(Canvas& c, const std::string& s, float size, Font f, float w) {
    if (c.textWidth(s, size, f) <= w) return s;
    std::string t = s;
    while (!t.empty() && c.textWidth(t + "\xE2\x80\xA6", size, f) > w) popUtf8(t);
    return t + "\xE2\x80\xA6";
}
std::vector<std::string> wrap(Canvas& c, const std::string& s, float size, float w, size_t most) {
    std::vector<std::string> lines;
    std::string line;
    for (const std::string& word : split(s, ' ')) {
        const std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && c.textWidth(longer, size) > w) lines.push_back(line), line = word;
        else line = longer;
    }
    if (!line.empty()) lines.push_back(line);
    if (lines.size() > most) {
        lines.resize(most);
        lines.back() += "\xE2\x80\xA6";
    }
    for (std::string& l : lines) l = fit(c, l, size, Font::Regular, w);
    return lines;
}

}  // namespace

void View::row(Canvas& c, const Item& it, float x, float y, float w, float h, bool selected, float a, const Settings& s) {
    const uint32_t accent = kAccents[static_cast<size_t>(s.accent)].rgb;
    const float size = h * 0.46f, ty = y + (h - size * 1.25f) / 2, pad = h * 0.42f;
    const bool off = !it.whyNot().empty();
    const float ta = a * (off ? 0.45f : 1.f);
    const uint32_t main = it.kind == Item::Kind::Info ? kDim : kText;
    float right = x + w - pad;  // where the label has to stop

    std::string value;
    switch (it.kind) {
    case Item::Kind::Toggle: {
        const bool on = it.isOn();
        const float th = h * 0.44f, tw = th * 1.8f, tx = right - tw, by = y + (h - th) / 2, dot = th * 0.72f;
        c.rect(tx, by, tw, th, rgba(on ? accent : 0x38414D, ta), th / 2);
        c.rect(on ? tx + tw - dot - th * 0.14f : tx + th * 0.14f, by + (th - dot) / 2, dot, dot, rgba(0xFFFFFF, ta * (on ? 1.f : 0.75f)), dot / 2);
        right = tx - pad * 0.6f;
        break;
    }
    case Item::Kind::Choice: {
        const auto options = it.options();
        const int i = it.index();
        value = i >= 0 && i < static_cast<int>(options.size()) ? options[static_cast<size_t>(i)] : "-";
        value = "\xE2\x80\xB9  " + fit(c, value, size, Font::Regular, w * 0.42f) + "  \xE2\x80\xBA";
        break;
    }
    case Item::Kind::Slider: {
        const float v = it.value(), part = it.high > it.low ? std::clamp((v - it.low) / (it.high - it.low), 0.f, 1.f) : 0.f;
        const std::string t = it.show ? it.show(v) : format("%g", std::round(v * 1000.f) / 1000.f);
        const float bw = w * 0.2f, bh = h * 0.12f, bx = right - bw, by = y + (h - bh) / 2;
        c.rect(bx, by, bw, bh, rgba(0x38414D, ta), bh / 2);
        if (part > 0.01f) c.rect(bx, by, bw * part, bh, rgba(accent, ta), bh / 2);
        const float knob = h * 0.26f;
        c.rect(bx + bw * part - knob / 2, y + (h - knob) / 2, knob, knob, rgba(0xFFFFFF, ta), knob / 2);
        c.text(t, bx - pad * 0.7f, ty, size, rgba(selected ? kText : kDim, ta), 2);
        right = bx - pad * 0.7f - c.textWidth(t, size) - pad * 0.5f;
        break;
    }
    case Item::Kind::Number: value = "\xE2\x80\xB9  " + (it.show ? it.show(it.value()) : format("%.3f", it.value())) + "  \xE2\x80\xBA"; break;
    case Item::Kind::Text: value = it.text ? fit(c, it.text(), size, Font::Regular, w * 0.45f) : ""; break;
    case Item::Kind::Link: value = "\xE2\x80\xBA"; break;
    default: break;
    }
    if (it.detail) {
        const std::string d = fit(c, it.detail(), size, Font::Regular, w * 0.5f);
        value = value.empty() ? d : d.empty() ? value : d + "   " + value;
    }
    if (!value.empty()) {
        c.text(value, right, ty, size, rgba(selected && it.kind != Item::Kind::Info ? kText : kDim, ta), 2);
        right -= c.textWidth(value, size) + pad * 0.5f;
    }
    if (const auto hk = it.id.empty() ? s.hotkeys.end() : s.hotkeys.find(it.id); hk != s.hotkeys.end()) {
        const std::string k = hk->second.text();
        const float ks = size * 0.78f, kw = c.textWidth(k, ks) + pad * 0.6f, kh = h * 0.48f;
        c.outline(right - kw, y + (h - kh) / 2, kw, kh, rgba(accent, ta * 0.8f), kh * 0.25f, h * 0.025f);
        c.text(k, right - kw / 2, y + (h - ks * 1.25f) / 2, ks, rgba(kText, ta * 0.9f), 1);
        right -= kw + pad * 0.4f;
    }
    c.text(fit(c, it.label, size, selected ? Font::Bold : Font::Regular, right - x - pad), x + pad, ty, size, rgba(main, ta), 0,
           selected ? Font::Bold : Font::Regular);
}

bool View::draw(Canvas& c, const Menu& menu, const Settings& s, double now, const std::string& busy) {
    const float dt = static_cast<float>(std::clamp(now - last_, 0.0, 0.1));
    last_ = now;
    const float goal = menu.isOpen() ? 1.f : 0.f;
    if (s.animations) {
        shown_ = approach(shown_, goal, dt, 18.f);
        if (std::fabs(shown_ - goal) < 0.01f) shown_ = goal;
    } else shown_ = goal;
    if (menu.moves() != moves_) moves_ = menu.moves(), slide_ = s.animations ? 0.f : 1.f, scroll_ = cursorY_ = -1;
    slide_ = std::min(1.f, slide_ + dt / 0.16f);
    if (shown_ <= 0.f) return cursorY_ = scroll_ = -1, false;

    const uint32_t accent = kAccents[static_cast<size_t>(s.accent)].rgb;
    const float k = s.scale, w = 0.50f * k, h = 0.042f * k, margin = 0.035f, head = 0.088f * k, a = shown_;
    const auto& items = menu.items();
    const int count = static_cast<int>(items.size()), rows = std::clamp(count, 1, kRows);
    const float bar = menu.typing() ? h * 1.15f : 0.f;
    const float out = (1.f - shown_) * 0.03f;
    const float x = s.rightSide ? c.aspect() - w - margin + out : margin - out;
    float y = margin;
    const float pad = h * 0.42f, radius = 0.010f * k;
    const bool asking = menu.typing() && !menu.searching();
    const float body = head + h * 0.8f + bar + static_cast<float>(rows) * h + h * 0.25f;

    c.blur(x, y, w, body, 0.02f * a);
    c.rect(x, y, w, body, rgba(kPanel, a * s.opacity), radius);

    // Header: the name, and the page's place.
    c.fade(x, y, w, head, rgba(kHeader, a * s.opacity), rgba(accent, a * 0.42f), true, radius);
    c.rect(x, y + head - 0.0025f * k, w, 0.0025f * k, rgba(accent, a));
    const std::string title = menu.depth() == 1 ? "SPOONER-VI" : menu.page().title;
    c.text(fit(c, title, head * 0.42f, Font::Title, w - pad * 2), x + pad, y + head * 0.27f, head * 0.42f, rgba(0xFFFFFF, a), 0, Font::Title);
    y += head;

    const float small = h * 0.36f, sy = y + (h * 0.8f - small * 1.25f) / 2;
    const std::string place = menu.depth() == 1 ? "Main menu" : menu.trail();
    const std::string number = count ? format("%d / %d", menu.cursor() + 1, count) : "";
    c.text(fit(c, place, small, Font::Regular, w * 0.75f), x + pad, sy, small, rgba(kDim, a));
    if (!busy.empty()) {
        const float pulse = 0.55f + 0.45f * static_cast<float>(std::sin(now * 6.0));
        c.text(fit(c, busy, small, Font::Regular, w * 0.4f), x + w - pad, sy, small, rgba(accent, a * pulse), 2);
    } else c.text(number, x + w - pad, sy, small, rgba(kDim, a), 2);
    y += h * 0.8f;
    c.rect(x, y, w, 0.001f, rgba(kLine, a));

    if (menu.typing()) {
        const float size = h * 0.46f, bx = x + pad * 0.6f, bw = w - pad * 1.2f, bh = h * 0.9f, by = y + (bar - bh) / 2;
        c.rect(bx, by, bw, bh, rgba(0x1C222B, a), radius * 0.6f);
        c.outline(bx, by, bw, bh, rgba(accent, a * 0.9f), radius * 0.6f, 0.0015f);
        const float ty = by + (bh - size * 1.25f) / 2;
        // The end of a long text is what is being typed.
        std::string t = menu.typed();
        while (!t.empty() && c.textWidth(t, size) > bw - pad * 1.6f) {
            size_t n = 1;
            while (n < t.size() && (static_cast<uint8_t>(t[n]) & 0xC0) == 0x80) n++;
            t.erase(0, n);
        }
        if (menu.typedSelected() && !t.empty()) c.rect(bx + pad * 0.55f, ty - size * 0.05f, c.textWidth(t, size) + pad * 0.3f, size * 1.45f, rgba(accent, a * 0.45f), size * 0.2f);
        c.text(t.empty() ? menu.typingTitle() : t, bx + pad * 0.7f, ty, size, rgba(t.empty() ? kDim : kText, a));
        if (std::fmod(now, 1.0) < 0.6) c.rect(bx + pad * 0.7f + c.textWidth(t, size) + 0.001f, by + bh * 0.2f, 0.0016f, bh * 0.6f, rgba(accent, a));
        y += bar;
    }

    // The list. It scrolls so the highlight stays off its ends.
    const int cur = std::clamp(menu.cursor(), 0, std::max(0, count - 1));
    float want = scroll_ < 0 ? static_cast<float>(cur - rows / 2) : scroll_;
    if (count > rows) want = std::clamp(want, static_cast<float>(cur - rows + 2), static_cast<float>(cur - 1));
    want = std::clamp(want, 0.f, static_cast<float>(std::max(0, count - rows)));
    want = std::round(want);
    if (scroll_ < 0 || !s.animations || std::fabs(want - scroll_) > kRows) scroll_ = want;
    // scroll_ is where the rows are drawn; it runs after WANT.
    const float drawn = scroll_ = std::fabs(want - scroll_) < 0.01f ? want : approach(scroll_, want, dt, 22.f);
    if (cursorY_ < 0 || !s.animations || std::fabs(cursorY_ - static_cast<float>(cur)) > kRows) cursorY_ = static_cast<float>(cur);
    cursorY_ = approach(cursorY_, static_cast<float>(cur), dt, 26.f);

    const float ease = 1.f - (1.f - slide_) * (1.f - slide_), sx = x + (1.f - ease) * 0.05f * static_cast<float>(menu.direction());
    const float la = a * ease * (asking ? 0.35f : 1.f), listH = static_cast<float>(rows) * h;
    c.clip(x, y, w, listH);
    if (!count) {
        const std::string none = menu.searching() ? (menu.typed().empty() ? "Type to search" : "Nothing found") : menu.page().empty;
        c.text(none, sx + pad, y + (h - h * 0.46f * 1.25f) / 2, h * 0.46f, rgba(kDim, la));
    } else {
        const float hy = y + (cursorY_ - drawn) * h;
        c.fade(sx + pad * 0.3f, hy + h * 0.05f, w - pad * 0.6f, h * 0.9f, rgba(accent, la * 0.38f), rgba(accent, la * 0.10f), true, radius * 0.6f);
        c.rect(sx + pad * 0.3f, hy + h * 0.2f, 0.003f * k, h * 0.6f, rgba(accent, la), 0.0015f * k);
        const int first = std::max(0, static_cast<int>(std::floor(drawn)));
        for (int i = first; i < std::min(count, first + rows + 2); i++)
            row(c, items[static_cast<size_t>(i)], sx, y + (static_cast<float>(i) - drawn) * h, w, h, i == cur, la, s);
    }
    c.unclip();
    if (count > rows) {
        const float th = std::max(h * 0.5f, listH * static_cast<float>(rows) / static_cast<float>(count));
        const float ty = y + (listH - th) * drawn / static_cast<float>(count - rows);
        c.rect(x + w - 0.004f * k, ty, 0.0025f * k, th, rgba(accent, a * 0.7f), 0.00125f * k);
    }
    y += listH + h * 0.25f;

    // Under the panel: what the option does, and the keys.
    if (!s.showHints) return true;
    y += 0.008f * k;
    std::string help;
    if (menu.binding()) help = "Press the keys for \"" + menu.bindingLabel() + "\". " + s.keys[KeyBack].text() + " removes its hotkey, Escape leaves it as it is.";
    else if (asking) help = menu.typingTitle() + ": type it, then Enter. Escape cancels.";
    else if (count) {
        const Item& it = items[static_cast<size_t>(cur)];
        help = it.whyNot();
        if (help.empty()) help = it.help;
    }
    const auto lines = wrap(c, help, small * 1.08f, w - pad * 2, 4);
    const std::string keys = menu.binding() || menu.typing()
                                 ? ""
                                 : s.keys[KeySelect].text() + " select    " + s.keys[KeyBack].text() + " back    " + s.keys[KeySearch].text() +
                                       " search    " + s.keys[KeyBind].text() + " hotkey    " + s.keys[KeyOpen].text() + " close";
    const float lh = small * 1.55f, box = static_cast<float>(lines.size() + (keys.empty() ? 0 : 1)) * lh + pad * 0.8f;
    if (lines.empty() && keys.empty()) return true;
    c.rect(x, y, w, box, rgba(kPanel, a * s.opacity), radius);
    c.rect(x, y + radius, 0.0025f * k, box - radius * 2, rgba(menu.binding() ? 0xF2B632 : accent, a));
    float ly = y + pad * 0.4f;
    for (const std::string& l : lines) c.text(l, x + pad, ly, small * 1.08f, rgba(kText, a * 0.9f)), ly += lh;
    if (!keys.empty()) c.text(fit(c, keys, small * 0.92f, Font::Regular, w - pad * 2), x + pad, ly + lh * 0.08f, small * 0.92f, rgba(kDim, a));
    return true;
}

}  // namespace sv
