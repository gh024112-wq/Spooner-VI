// The menu's model: pages of options, moving through them, search, typing, and hotkeys. It draws nothing (ui/view.h
// does) and calls nothing of the game, so the unit tests run it as it is.
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/settings.h"

namespace sv {

struct Page;
using PageRef = std::shared_ptr<Page>;

struct Item {
    enum class Kind { Action, Toggle, Choice, Slider, Number, Link, Text, Info };
    Kind kind = Kind::Info;
    std::string id;       // stays the same across versions: hotkeys are kept by it. "" = can't have a hotkey
    std::string label;
    std::string help;
    std::function<void()> run;                   // Action
    std::function<bool()> isOn;                  // Toggle
    std::function<void(bool)> setOn;
    std::function<std::vector<std::string>()> options;  // Choice
    std::function<int()> index;
    std::function<void(int)> setIndex;
    std::function<float()> value;                // Slider
    std::function<void(float)> setValue;
    float low = 0, high = 1, step = 0.1f;
    std::function<std::string(float)> show;
    std::function<float()> stepBy;               // Number: how far Left and Right go (value, setValue, show as above)
    std::function<std::string()> text;           // Text: what is there now
    std::function<void(const std::string&)> setText;
    PageRef page;                                // Link: a page that is always the same...
    std::function<PageRef()> open;               // ...or one made when it is opened
    std::function<std::string()> detail;         // a word at the right end of the row
    std::function<void()> side;                  // Action: Left or Right on it (stars a name in a list)
    std::function<std::string()> blocked;        // why it can't be used now, "" when it can

    Item& tip(std::string t) { help = std::move(t); return *this; }
    Item& note(std::function<std::string()> f) { detail = std::move(f); return *this; }
    Item& unless(std::function<std::string()> why) { blocked = std::move(why); return *this; }
    std::string whyNot() const { return blocked ? blocked() : std::string(); }
};

struct Page : std::enable_shared_from_this<Page> {
    std::string title;
    std::vector<Item> items;
    // A page with REFILL is filled again each time it is shown or refreshed; one without keeps its items, and its
    // options are found by search and can have hotkeys.
    std::function<void(Page&)> refill;
    // Search inside this page, for the long lists. Without it, search looks through the page's own items.
    std::function<void(const std::string& query, std::vector<Item>& out)> search;
    std::string empty = "Nothing here yet";

    static PageRef make(std::string title) {
        auto p = std::make_shared<Page>();
        p->title = std::move(title);
        return p;
    }
    static PageRef live(std::string title, std::function<void(Page&)> fill) {
        auto p = make(std::move(title));
        p->refill = std::move(fill);
        return p;
    }

    Item& action(std::string id, std::string label, std::function<void()> run);
    Item& toggle(std::string id, std::string label, std::function<bool()> isOn, std::function<void(bool)> setOn);
    Item& toggle(std::string id, std::string label, bool* value, std::function<void(bool)> changed = {});
    Item& choice(std::string id, std::string label, std::vector<std::string> options, std::function<int()> index, std::function<void(int)> set);
    Item& choice(std::string id, std::string label, std::vector<std::string> options, int* value, std::function<void(int)> changed = {});
    Item& slider(std::string id, std::string label, float low, float high, float step, std::function<float()> value,
                 std::function<void(float)> set, std::function<std::string(float)> show = {});
    Item& number(std::string id, std::string label, std::function<float()> stepBy, std::function<float()> value, std::function<void(float)> set,
                 std::function<std::string(float)> show = {});
    Item& link(std::string label, PageRef page);
    Item& link(std::string label, std::function<PageRef()> open);
    Item& input(std::string id, std::string label, std::function<std::string()> text, std::function<void(const std::string&)> set);
    Item& info(std::string label, std::function<std::string()> detail = {});
};

enum class Nav { Up, Down, Left, Right, Select, Back, PageUp, PageDown, First, Last };

class Menu {
public:
    explicit Menu(Settings& settings) : settings_(settings) {}

    void setRoot(PageRef root);
    bool isOpen() const { return open_; }
    void setOpen(bool open);

    void nav(Nav n);
    void push(PageRef page);
    void back();
    void refresh();  // fills the page shown again, keeping the place

    // Search. Everything = from the first page: all options, and every provider's names.
    using Provider = std::function<void(const std::string& query, std::vector<Item>& out)>;
    void addProvider(Provider p) { providers_.push_back(std::move(p)); }
    void startSearch();
    bool searching() const { return typing_ == Typing::Search; }

    // Asks for a text; DONE gets it when Enter is pressed.
    void ask(std::string title, std::string start, std::function<void(const std::string&)> done);
    // Asks for yes or no on a page of its own.
    void confirm(std::string question, std::string yes, std::function<void()> then);
    bool typing() const { return typing_ != Typing::None; }
    const std::string& typed() const { return typed_; }
    bool typedSelected() const { return typedSelected_; }  // what was there before: the next key replaces it
    void typeKeep() { typedSelected_ = false; }
    const std::string& typingTitle() const { return typingTitle_; }
    void type(const std::string& utf8);
    void typeBackspace();
    void typeEnter();
    void typeCancel();

    // Hotkeys. startBind waits for a chord for the option under the cursor; giveChord takes it.
    void startBind();
    bool binding() const { return !bindId_.empty(); }
    const std::string& bindingLabel() const { return bindLabel_; }
    void giveChord(const Chord& c);  // one that isn't valid takes the hotkey off
    void cancelBind() { bindId_.clear(); }
    // Runs the option with this id, wherever the menu is. FALSE when there is none.
    bool runById(const std::string& id);
    bool runChord(const Chord& c);
    // Options that aren't on a fixed page ("vehicle.spawn:banshee"): RUN gets what follows the prefix.
    void addResolver(std::string prefix, std::function<bool(const std::string& rest)> run) { resolvers_[std::move(prefix)] = std::move(run); }
    std::string labelOf(const std::string& id) const;

    const Page& page() const { return *stack_.back().page; }
    const std::vector<Item>& items() const { return typing_ == Typing::Search ? found_ : page().items; }
    int cursor() const { return typing_ == Typing::Search ? foundCursor_ : stack_.back().cursor; }
    size_t depth() const { return stack_.size(); }
    std::string trail() const;       // "Vehicle > Customize"
    int moves() const { return moves_; }        // changes with each page change; the view starts its slide on it
    int direction() const { return direction_; }  // 1 deeper, -1 back

    // Ids given to two options: a mistake in a module.
    const std::vector<std::string>& duplicateIds() const { return duplicates_; }
    size_t indexed() const { return byId_.size(); }

    std::function<void(const std::string&)> notify = [](const std::string&) {};
    std::function<void()> settingsChanged = [] {};

private:
    enum class Typing { None, Search, Ask };
    struct Level { PageRef page; int cursor = 0; };
    struct Place { PageRef page; size_t index; std::string trail; };
    void walk(const PageRef& p, const std::string& trail, int depth);
    void fill(Level& l);
    void runSearch();
    void use(const Item& item);
    void step(const Item& item, int dir);
    void moved(int dir) { moves_++, direction_ = dir; }

    Settings& settings_;
    std::vector<Level> stack_;
    bool open_ = false;
    int moves_ = 0, direction_ = 1;

    Typing typing_ = Typing::None;
    std::string typed_, typingTitle_;
    bool typedSelected_ = false;
    std::function<void(const std::string&)> typedDone_;
    std::vector<Item> found_;
    int foundCursor_ = 0;

    std::string bindId_, bindLabel_;
    std::unordered_map<std::string, Place> byId_;
    std::vector<Place> order_;
    std::vector<std::string> duplicates_;
    std::vector<Provider> providers_;
    std::unordered_map<std::string, std::function<bool(const std::string&)>> resolvers_;
};

}  // namespace sv
