// The lists of names in data\catalog\*.tsv (docs/CATALOGS.md). A file is lines of
//   @Shelf/Group          starts a group ("/" separates levels, one or two)
//   name<TAB>extra...     an entry of it
//   # comment
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sv {

struct Entry {
    std::string_view name;
    std::string_view extra;  // the text after the first tab, "" for none
    int group = 0;
};
struct Group {
    std::string_view shelf;  // "" for a group on no shelf
    std::string_view title;
    size_t first = 0, count = 0;
};

class Catalog {
public:
    Catalog() = default;
    Catalog(const Catalog&) = delete;
    Catalog& operator=(const Catalog&) = delete;

    bool parse(std::string text, std::string& error);
    bool load(const std::wstring& path, std::string& error);
    const std::vector<Group>& groups() const { return groups_; }
    const std::vector<Entry>& entries() const { return entries_; }
    // The best LIMIT entries for QUERY, best first.
    std::vector<const Entry*> search(std::string_view query, size_t limit) const;
    const Entry* find(std::string_view name) const;

private:
    std::string text_, folded_;  // the same, made ready to search
    std::vector<Group> groups_;
    std::vector<Entry> entries_;
};

}  // namespace sv
