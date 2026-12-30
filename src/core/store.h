// Files on disk: whole-file reads, writes that can't leave half a file, and folders of saves.
#pragma once
#include <string>
#include <vector>

#include "core/json.h"

namespace sv {

bool readFile(const std::wstring& path, std::string& out, std::string& error);
// Writes to a file beside PATH first, then puts it in PATH's place: a crash leaves the old one or the new one.
bool writeFile(const std::wstring& path, const std::string& text, std::string& error);
bool makeFolder(const std::wstring& path);

// One folder of saves, a JSON file each. Names are the player's, made safe for Windows.
class Store {
public:
    explicit Store(std::wstring folder) : folder_(std::move(folder)) {}
    const std::wstring& folder() const { return folder_; }
    std::vector<std::string> list() const;  // names without .json, A to Z
    bool has(const std::string& name) const;
    bool load(const std::string& name, Json& out, std::string& error) const;
    bool save(const std::string& name, const Json& j, std::string& error) const;
    // Moves the file into the folder's "deleted" folder, so a slip can be undone by hand.
    bool remove(const std::string& name, std::string& error) const;
    bool rename(const std::string& from, const std::string& to, std::string& error) const;
    // NAME, or "NAME 2", "NAME 3"... when it is taken.
    std::string freeName(const std::string& name) const;

private:
    std::wstring path(const std::string& name) const;
    std::wstring folder_;
};

}  // namespace sv
