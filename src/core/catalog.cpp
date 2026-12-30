#include "core/catalog.h"

#include <algorithm>

#include "core/store.h"
#include "core/text.h"

namespace sv {

bool Catalog::parse(std::string text, std::string& error) {
    text_ = std::move(text);
    folded_ = fold(text_);
    groups_.clear(), entries_.clear();
    std::string_view all = text_;
    if (all.substr(0, 3) == "\xEF\xBB\xBF") all.remove_prefix(3);
    int line = 0;
    while (!all.empty()) {
        const size_t end = all.find('\n');
        std::string_view l = all.substr(0, end);
        all = end == std::string_view::npos ? std::string_view{} : all.substr(end + 1);
        line++;
        if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
        if (l.empty() || l[0] == '#') continue;
        if (l[0] == '@') {
            l.remove_prefix(1);
            const size_t slash = l.find('/');
            Group g;
            if (slash != std::string_view::npos) g.shelf = l.substr(0, slash), g.title = l.substr(slash + 1);
            else g.title = l;
            if (g.title.empty()) return error = format("line %d: a group with no title", line), false;
            g.first = entries_.size();
            groups_.push_back(g);
            continue;
        }
        if (groups_.empty()) return error = format("line %d: a name before the first group", line), false;
        const size_t tab = l.find('\t');
        Entry e;
        e.name = l.substr(0, tab);
        if (tab != std::string_view::npos) e.extra = l.substr(tab + 1);
        e.group = static_cast<int>(groups_.size()) - 1;
        if (e.name.empty()) return error = format("line %d: an entry with no name", line), false;
        entries_.push_back(e);
        groups_.back().count++;
    }
    return true;
}

bool Catalog::load(const std::wstring& path, std::string& error) {
    std::string text;
    return readFile(path, text, error) && parse(std::move(text), error);
}

std::vector<const Entry*> Catalog::search(std::string_view query, size_t limit) const {
    std::vector<std::pair<int, const Entry*>> hits;
    const Matcher m(query);
    for (const Entry& e : entries_)
        if (const int s = m.score(std::string_view(folded_).substr(static_cast<size_t>(e.name.data() - text_.data()), e.name.size()))) hits.emplace_back(s, &e);
    const size_t n = std::min(limit, hits.size());
    std::partial_sort(hits.begin(), hits.begin() + static_cast<ptrdiff_t>(n), hits.end(),
                      [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
    std::vector<const Entry*> out;
    for (size_t i = 0; i < n; i++) out.push_back(hits[i].second);
    return out;
}

const Entry* Catalog::find(std::string_view name) const {
    for (const Entry& e : entries_)
        if (e.name == name) return &e;
    return nullptr;
}

}  // namespace sv
