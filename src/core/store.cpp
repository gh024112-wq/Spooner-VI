#include "core/store.h"

#include <windows.h>

#include <algorithm>

#include "core/text.h"

namespace sv {
namespace {

constexpr LONGLONG kMaxFile = 32ll << 20;

std::string lastError(const char* what) {
    const DWORD e = GetLastError();
    const char* why = e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? "it isn't there"
                      : e == ERROR_ACCESS_DENIED                             ? "Windows denied access"
                      : e == ERROR_DISK_FULL                                 ? "the disk is full"
                      : e == ERROR_SHARING_VIOLATION                         ? "another program has it open"
                                                                             : nullptr;
    return why ? format("%s: %s", what, why) : format("%s: Windows error %lu", what, e);
}

struct File {
    HANDLE h;
    ~File() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
};

}  // namespace

bool readFile(const std::wstring& path, std::string& out, std::string& error) {
    File f{CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr)};
    if (f.h == INVALID_HANDLE_VALUE) return error = lastError("could not open the file"), false;
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(f.h, &size)) return error = lastError("could not read the file"), false;
    if (size.QuadPart > kMaxFile) return error = "the file is too big", false;
    out.resize(static_cast<size_t>(size.QuadPart));
    DWORD got = 0;
    if (!out.empty() && (!ReadFile(f.h, out.data(), static_cast<DWORD>(out.size()), &got, nullptr) || got != out.size()))
        return error = lastError("could not read the file"), false;
    return true;
}

bool writeFile(const std::wstring& path, const std::string& text, std::string& error) {
    const std::wstring temp = path + L".new";
    {
        File f{CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)};
        if (f.h == INVALID_HANDLE_VALUE) return error = lastError("could not write the file"), false;
        DWORD wrote = 0;
        if (!WriteFile(f.h, text.data(), static_cast<DWORD>(text.size()), &wrote, nullptr) || wrote != text.size() || !FlushFileBuffers(f.h)) {
            error = lastError("could not write the file");
            CloseHandle(f.h), f.h = INVALID_HANDLE_VALUE;
            DeleteFileW(temp.c_str());
            return false;
        }
    }
    if (MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    error = lastError("could not write the file");
    DeleteFileW(temp.c_str());
    return false;
}

bool makeFolder(const std::wstring& path) {
    if (CreateDirectoryW(path.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS) return true;
    const size_t up = path.find_last_of(L"\\/");
    return up != std::wstring::npos && up > 2 && makeFolder(path.substr(0, up)) &&
           (CreateDirectoryW(path.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS);
}

std::wstring Store::path(const std::string& name) const {
    const std::string safe = safeFileName(name);
    // A file from someone else can have a longer name than the ones given here: then it is that file.
    if (!safe.empty() && safe.size() < name.size() && name.find_first_of("<>:\"/\\|?*") == std::string::npos) {
        const std::wstring as = folder_ + L"\\" + widen(name) + L".json";
        if (GetFileAttributesW(as.c_str()) != INVALID_FILE_ATTRIBUTES) return as;
    }
    return folder_ + L"\\" + widen(safe) + L".json";
}

std::vector<std::string> Store::list() const {
    std::vector<std::string> out;
    WIN32_FIND_DATAW d;
    const HANDLE h = FindFirstFileW((folder_ + L"\\*.json").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        const std::wstring n = d.cFileName;
        // The pattern also finds longer extensions through a file's short name.
        if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n.size() > 5 && _wcsicmp(n.c_str() + n.size() - 5, L".json") == 0)
            out.push_back(narrow(n.substr(0, n.size() - 5)));
    } while (FindNextFileW(h, &d));
    FindClose(h);
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); });
    return out;
}

bool Store::has(const std::string& name) const {
    return !safeFileName(name).empty() && GetFileAttributesW(path(name).c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool Store::load(const std::string& name, Json& out, std::string& error) const {
    if (safeFileName(name).empty()) return error = "the name can't be used", false;
    std::string text;
    return readFile(path(name), text, error) && Json::parse(text, out, error);
}

bool Store::save(const std::string& name, const Json& j, std::string& error) const {
    if (safeFileName(name).empty()) return error = "the name can't be used", false;
    if (!makeFolder(folder_)) return error = lastError("could not make the folder"), false;
    return writeFile(path(name), j.dump(), error);
}

bool Store::remove(const std::string& name, std::string& error) const {
    if (safeFileName(name).empty()) return error = "the name can't be used", false;
    const std::wstring bin = folder_ + L"\\deleted";
    if (!makeFolder(bin)) return error = lastError("could not make the folder"), false;
    const Store to(bin);
    if (MoveFileExW(path(name).c_str(), to.path(to.freeName(name)).c_str(), 0)) return true;
    return error = lastError("could not delete it"), false;
}

bool Store::rename(const std::string& from, const std::string& to, std::string& error) const {
    if (safeFileName(from).empty() || safeFileName(to).empty()) return error = "the name can't be used", false;
    if (lower(safeFileName(from)) != lower(safeFileName(to)) && has(to)) return error = "that name is taken", false;
    if (MoveFileExW(path(from).c_str(), path(to).c_str(), 0)) return true;
    return error = lastError("could not rename it"), false;
}

std::string Store::freeName(const std::string& name) const {
    std::string base = safeFileName(name);
    if (base.empty()) base = "Untitled";
    if (!has(base)) return base;
    for (int i = 2;; i++) {
        // The name makes room for the number: cut off the end, it would give the same taken name for ever.
        const std::string number = format(" %d", i), n = trim(cutUtf8(base, kMaxFileName - number.size())) + number;
        if (!has(n)) return n;
    }
}

}  // namespace sv
