#include "ui/menu.h"

#include <algorithm>
#include <cmath>
#include <unordered_set>

#include "core/text.h"

namespace sv {

// ---- Page ----------------------------------------------------------------------------------------------------------

static Item& add(Page& p, Item::Kind kind, std::string id, std::string label) {
    Item& i = p.items.emplace_back();
    i.kind = kind;
    i.id = std::move(id);
    i.label = std::move(label);
    return i;
}

Item& Page::action(std::string id, std::string label, std::function<void()> run) {
    Item& i = add(*this, Item::Kind::Action, std::move(id), std::move(label));
    i.run = std::move(run);
    return i;
}
Item& Page::toggle(std::string id, std::string label, std::function<bool()> isOn, std::function<void(bool)> setOn) {
    Item& i = add(*this, Item::Kind::Toggle, std::move(id), std::move(label));
    i.isOn = std::move(isOn), i.setOn = std::move(setOn);
    return i;
}
Item& Page::toggle(std::string id, std::string label, bool* value, std::function<void(bool)> changed) {
    return toggle(std::move(id), std::move(label), [value] { return *value; },
                  [value, changed = std::move(changed)](bool on) { *value = on; if (changed) changed(on); });
}
Item& Page::choice(std::string id, std::string label, std::vector<std::string> options, std::function<int()> index, std::function<void(int)> set) {
    Item& i = add(*this, Item::Kind::Choice, std::move(id), std::move(label));
    i.options = [o = std::move(options)] { return o; };
    i.index = std::move(index), i.setIndex = std::move(set);
    return i;
}
Item& Page::choice(std::string id, std::string label, std::vector<std::string> options, int* value, std::function<void(int)> changed) {
    return choice(std::move(id), std::move(label), std::move(options), [value] { return *value; },
                  [value, changed = std::move(changed)](int v) { *value = v; if (changed) changed(v); });
}
Item& Page::slider(std::string id, std::string label, float low, float high, float step, std::function<float()> value,
                   std::function<void(float)> set, std::function<std::string(float)> show) {
    Item& i = add(*this, Item::Kind::Slider, std::move(id), std::move(label));
    i.low = low, i.high = high, i.step = step;
    i.value = std::move(value), i.setValue = std::move(set), i.show = std::move(show);
    return i;
}
Item& Page::number(std::string id, std::string label, std::function<float()> stepBy, std::function<float()> value, std::function<void(float)> set,
                   std::function<std::string(float)> show) {
    Item& i = add(*this, Item::Kind::Number, std::move(id), std::move(label));
    i.stepBy = std::move(stepBy), i.value = std::move(value), i.setValue = std::move(set), i.show = std::move(show);
    return i;
}
Item& Page::link(std::string label, PageRef page) {
    Item& i = add(*this, Item::Kind::Link, "", std::move(label));
    i.page = std::move(page);
    return i;
}
Item& Page::link(std::string label, std::function<PageRef()> open) {
    Item& i = add(*this, Item::Kind::Link, "", std::move(label));
    i.open = std::move(open);
    return i;
}
Item& Page::input(std::string id, std::string label, std::function<std::string()> text, std::function<void(const std::string&)> set) {
    Item& i = add(*this, Item::Kind::Text, std::move(id), std::move(label));
    i.text = std::move(text), i.setText = std::move(set);
    return i;
}
Item& Page::info(std::string label, std::function<std::string()> detail) {
    Item& i = add(*this, Item::Kind::Info, "", std::move(label));
    i.detail = std::move(detail);
    return i;
}

// ---- Menu ----------------------------------------------------------------------------------------------------------

void Menu::setRoot(PageRef root) {
    stack_.clear(), byId_.clear(), order_.clear(), duplicates_.clear();
    stack_.push_back({std::move(root), 0});
    walk(stack_[0].page, "", 0);
}

// Every option on the pages that stay the same, for search and hotkeys.
void Menu::walk(const PageRef& p, const std::string& trail, int depth) {
    if (depth > 8 || p->refill) return;
    const std::string here = depth == 0 ? "" : trail.empty() ? p->title : trail + " > " + p->title;
    for (size_t i = 0; i < p->items.size(); i++) {
        const Item& it = p->items[i];
        if (!it.id.empty()) {
            if (!byId_.emplace(it.id, Place{p, i, here}).second) duplicates_.push_back(it.id);
            else order_.push_back({p, i, here});
        } else if (it.kind == Item::Kind::Link) order_.push_back({p, i, here});
        if (it.page) walk(it.page, here, depth + 1);
    }
}

void Menu::setOpen(bool open) {
    if (open == open_) return;
    open_ = open;
    typing_ = Typing::None;
    bindId_.clear();
    if (open) refresh();
}

void Menu::fill(Level& l) {
    if (l.page->refill) {
        // Keeps the page alive and its items whole while an option's own callback refreshes the page it is on.
        std::vector<Item> old;
        old.swap(l.page->items);
        l.page->refill(*l.page);
    }
    l.cursor = std::clamp(l.cursor, 0, std::max(0, static_cast<int>(l.page->items.size()) - 1));
}

void Menu::refresh() {
    if (!stack_.empty()) fill(stack_.back());
    if (typing_ == Typing::Search) runSearch();
}

void Menu::push(PageRef page) {
    if (!page) return;
    setOpen(true);  // a hotkey's option can ask something or open a page while the menu is closed
    typing_ = Typing::None;
    stack_.push_back({std::move(page), 0});
    fill(stack_.back());
    // Starts on the first option that does something.
    auto& items = stack_.back().page->items;
    for (size_t i = 0; i < items.size(); i++)
        if (items[i].kind != Item::Kind::Info) { stack_.back().cursor = static_cast<int>(i); break; }
    moved(1);
}

void Menu::back() {
    if (stack_.size() <= 1) return setOpen(false);
    stack_.pop_back();
    fill(stack_.back());
    moved(-1);
}

std::string Menu::trail() const {
    std::string s;
    for (size_t i = 1; i < stack_.size(); i++) s += (i > 1 ? "  \xE2\x80\xBA  " : "") + stack_[i].page->title;
    return s;
}

void Menu::nav(Nav n) {
    if (stack_.empty()) return;
    int& at = typing_ == Typing::Search ? foundCursor_ : stack_.back().cursor;
    const int count = static_cast<int>(items().size());
    if (n == Nav::Back) return typing_ != Typing::None ? typeCancel() : back();
    if (!count) return;
    at = std::clamp(at, 0, count - 1);
    switch (n) {
    case Nav::Up: at = (at + count - 1) % count; return;
    case Nav::Down: at = (at + 1) % count; return;
    case Nav::PageUp: at = std::max(0, at - 10); return;
    case Nav::PageDown: at = std::min(count - 1, at + 10); return;
    case Nav::First: at = 0; return;
    case Nav::Last: at = count - 1; return;
    default: break;
    }
    // A copy: what it runs may fill the page again.
    const Item item = items()[static_cast<size_t>(at)];
    if (const std::string why = item.whyNot(); !why.empty()) return notify(why);
    if (n == Nav::Select) use(item);
    else step(item, n == Nav::Left ? -1 : 1);
}

void Menu::use(const Item& item) {
    switch (item.kind) {
    case Item::Kind::Action: if (item.run) item.run(); break;
    case Item::Kind::Toggle: item.setOn(!item.isOn()); break;
    case Item::Kind::Choice: step(item, 1); break;
    case Item::Kind::Slider:
    case Item::Kind::Number:
        ask(item.label, format("%g", item.value()), [this, item](const std::string& t) {
            const auto v = parseFloat(t);
            if (!v) return notify("That is not a number");
            item.setValue(item.kind == Item::Kind::Number ? *v : std::clamp(*v, item.low, item.high));
        });
        break;
    case Item::Kind::Link: push(item.page ? item.page : item.open ? item.open() : nullptr); break;
    case Item::Kind::Text: ask(item.label, item.text ? item.text() : "", item.setText); break;
    case Item::Kind::Info: break;
    }
}

void Menu::step(const Item& item, int dir) {
    if (item.kind == Item::Kind::Action && item.side) return item.side();
    if (item.kind == Item::Kind::Toggle) return item.setOn(dir > 0);
    if (item.kind == Item::Kind::Number) return item.setValue(item.value() + static_cast<float>(dir) * item.stepBy());
    if (item.kind == Item::Kind::Choice) {
        const int n = static_cast<int>(item.options().size());
        if (n) item.setIndex(((item.index() + dir) % n + n) % n);
    } else if (item.kind == Item::Kind::Slider) {
        // Lands on whole steps from the low end, so a value never drifts.
        const float at = std::round((item.value() - item.low) / item.step) + static_cast<float>(dir);
        item.setValue(std::clamp(item.low + at * item.step, item.low, item.high));
    }
}

// ---- Typing and search ---------------------------------------------------------------------------------------------

void Menu::startSearch() {
    typing_ = Typing::Search;
    typed_.clear();
    typedSelected_ = false;
    typingTitle_ = stack_.size() == 1 ? "Search everything" : "Search " + page().title;
    foundCursor_ = 0;
    runSearch();
}

void Menu::ask(std::string title, std::string start, std::function<void(const std::string&)> done) {
    typing_ = Typing::Ask;
    typingTitle_ = std::move(title);
    typed_ = std::move(start);
    typedSelected_ = !typed_.empty();
    typedDone_ = std::move(done);
}

void Menu::confirm(std::string question, std::string yes, std::function<void()> then) {
    auto p = Page::make(std::move(question));
    p->action("", "No, go back", [this] { back(); });
    p->action("", std::move(yes), [this, then = std::move(then)] { back(); then(); refresh(); });
    push(p);
}

void Menu::type(const std::string& utf8) {
    if (typing_ == Typing::None) return;
    for (char c : utf8)
        if (static_cast<uint8_t>(c) < 32 || c == 127) return;
    if (std::exchange(typedSelected_, false)) typed_.clear();
    if (typed_.size() + utf8.size() > 200) return;
    typed_ += utf8;
    if (typing_ == Typing::Search) foundCursor_ = 0, runSearch();
}
void Menu::typeBackspace() {
    if (std::exchange(typedSelected_, false)) typed_.clear();
    else popUtf8(typed_);
    if (typing_ == Typing::Search) foundCursor_ = 0, runSearch();
}
void Menu::typeEnter() {
    if (typing_ == Typing::Search) return nav(Nav::Select);
    if (typing_ != Typing::Ask) return;
    typing_ = Typing::None;
    if (typedDone_) typedDone_(typed_);
    refresh();
}
void Menu::typeCancel() {
    typing_ = Typing::None;
    found_.clear();
}

void Menu::runSearch() {
    found_.clear();
    const std::string q = trim(typed_);
    if (q.empty()) return;
    if (page().search) return page().search(q, found_);
    std::vector<std::pair<int, Item>> hits;
    if (stack_.size() == 1) {
        for (const Place& pl : order_) {
            const Item& it = pl.page->items[pl.index];
            int s = matchScore(it.label, q);
            if (!s && it.kind != Item::Kind::Link) s = matchScore(pl.trail + " " + it.label, q) / 2;
            if (!s) continue;
            Item copy = it;
            if (!copy.detail && copy.kind == Item::Kind::Action) copy.detail = [t = pl.trail] { return t; };
            copy.help = pl.trail + (it.help.empty() ? "" : ". " + it.help);
            hits.emplace_back(s, std::move(copy));
        }
    } else {
        for (const Item& it : page().items)
            if (const int s = matchScore(it.label, q)) hits.emplace_back(s, it);
    }
    std::stable_sort(hits.begin(), hits.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    if (hits.size() > 200) hits.resize(200);
    for (auto& h : hits) found_.push_back(std::move(h.second));
    if (stack_.size() == 1 && q.size() >= 2)
        for (const Provider& p : providers_) p(q, found_);
}

// ---- Hotkeys -------------------------------------------------------------------------------------------------------

void Menu::startBind() {
    if (items().empty()) return;
    const Item& it = items()[static_cast<size_t>(cursor())];
    if (it.id.empty() || it.kind == Item::Kind::Info) return notify("This option can't have a hotkey");
    bindId_ = it.id;
    bindLabel_ = it.label;
}

void Menu::giveChord(const Chord& c) {
    const std::string id = std::exchange(bindId_, "");
    if (id.empty()) return;
    if (!c.valid()) {
        if (settings_.hotkeys.erase(id)) notify("Hotkey removed: " + bindLabel_);
        settingsChanged();
        return;
    }
    if (c == settings_.keys[KeyOpen]) return notify(c.text() + " opens the menu. Pick another");
    std::string was;
    for (auto it = settings_.hotkeys.begin(); it != settings_.hotkeys.end();)
        if (it->second == c && it->first != id) was = labelOf(it->first), it = settings_.hotkeys.erase(it);
        else ++it;
    settings_.hotkeys[id] = c;
    notify(c.text() + ": " + bindLabel_ + (was.empty() ? "" : " (was " + was + ")"));
    settingsChanged();
}

std::string Menu::labelOf(const std::string& id) const {
    if (const auto it = byId_.find(id); it != byId_.end()) return it->second.page->items[it->second.index].label;
    const size_t colon = id.find(':');
    return colon == std::string::npos ? id : prettyName(id.substr(colon + 1));
}

bool Menu::runById(const std::string& id) {
    if (const auto it = byId_.find(id); it != byId_.end()) {
        const Item item = it->second.page->items[it->second.index];
        if (const std::string why = item.whyNot(); !why.empty()) return notify(why), true;
        if (item.kind == Item::Kind::Slider || item.kind == Item::Kind::Number || item.kind == Item::Kind::Text) {  // these ask for a value: in the menu
            setOpen(true);
            use(item);
            return true;
        }
        use(item);
        if (item.kind == Item::Kind::Toggle) notify(item.label + (item.isOn() ? ": on" : ": off"));
        if (item.kind == Item::Kind::Choice) notify(item.label + ": " + item.options()[static_cast<size_t>(item.index())]);
        return true;
    }
    const size_t colon = id.find(':');
    if (colon == std::string::npos) return false;
    const auto r = resolvers_.find(id.substr(0, colon));
    return r != resolvers_.end() && r->second(id.substr(colon + 1));
}

bool Menu::runChord(const Chord& c) {
    for (const auto& [id, chord] : settings_.hotkeys)
        if (chord == c) {
            const std::string which = id;
            if (!runById(which)) notify("That hotkey's option isn't there any more: " + which);
            return true;
        }
    return false;
}

}  // namespace sv
