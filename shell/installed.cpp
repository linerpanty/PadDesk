// Manage only the entries installed by Get programs. An ordinary installer, including
// 7-Zip's own installer, remains in charge of its files and registry entries.
#include "programs.hpp"
#include "start.hpp"
#include "texts.hpp"

#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <tlhelp32.h>

#include <algorithm>
#include <set>

namespace programs {
namespace {

struct Entry {
    const wchar_t *id, *title, *dir, *exe;
};

constexpr Entry entries[] = {
    {L"chrome", L"Google Chrome", L"C:\\Program Files\\Google\\Chrome\\Application", L"chrome.exe"},
    {L"vlc", L"VLC", L"C:\\Program Files\\VideoLAN\\VLC", L"vlc.exe"},
    {L"notepadpp", L"Notepad++", L"C:\\Program Files\\Notepad++", L"notepad++.exe"},
    {L"7zip", L"7-Zip", L"C:\\Program Files\\7-Zip", L"7z.exe"},
    {L"everything", L"Everything", L"C:\\Program Files\\Everything", L"Everything.exe"},
    {L"openssh", L"OpenSSH", L"C:\\Windows\\System32\\OpenSSH", L"ssh.exe"},
};

const Entry *entry(const wchar_t *id) {
    for (const auto &e : entries)
        if (!wcscmp(e.id, id)) return &e;
    return nullptr;
}

std::wstring path(const Entry &e) { return std::wstring(e.dir) + L"\\" + e.exe; }
std::wstring receipt(const Entry &e) { return std::wstring(L"C:\\ProgramData\\PocketNT\\") + e.id + L".done"; }
bool vendor(const Entry &e) { return !wcscmp(e.id, L"7zip"); }

constexpr wchar_t inventory_name[] = L".paddesk-files";
constexpr wchar_t tag_name[] = L".paddesk-menu";
constexpr wchar_t key[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\";
std::wstring ours(const Entry &e) { return std::wstring(key) + L"PadDesk." + e.id; }

// A stale receipt must not turn an independently installed copy into a menu installation.
bool ordinary(const Entry &e) {
    if (vendor(e)) return false;
    for (const wchar_t *name : {L"uninstall.exe", L"unins000.exe", L"uninst.exe"})
        if (PathFileExistsW((std::wstring(e.dir) + L"\\" + name).c_str())) return true;
    auto registered = [](const wchar_t *name) {
        const auto subkey = std::wstring(key) + name;
        for (HKEY root : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE}) {
            DWORD bytes = 0;
            if (RegGetValueW(root, subkey.c_str(), L"UninstallString", RRF_RT_ANY, nullptr, nullptr, &bytes) == ERROR_SUCCESS && bytes)
                return true;
        }
        return false;
    };
    return registered(e.title) || (!wcscmp(e.id, L"vlc") && registered(L"VLC media player"));
}

bool plain_path(std::wstring file, bool directory = false) {
    for (;;) {
        const DWORD attr = GetFileAttributesW(file.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_REPARSE_POINT) || directory != ((attr & FILE_ATTRIBUTE_DIRECTORY) != 0)) return false;
        const size_t at = file.rfind(L'\\');
        if (at <= 2 || at == std::wstring::npos) return true;
        file.resize(at);
        directory = true;
    }
}

std::string marker(const std::wstring &file) {
    if (!plain_path(file)) return {};
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    char buf[32];
    DWORD n = 0;
    const bool ok = ReadFile(h, buf, sizeof buf, &n, nullptr) && n < sizeof buf;
    CloseHandle(h);
    if (!ok) return {};
    if (n && buf[n - 1] == '\n') {
        --n;
        if (n && buf[n - 1] == '\r') --n;
    }
    return std::string(buf, n);
}

bool managed(const Entry &e) {
    if (!plain_path(path(e)) || ordinary(e)) return false;
    const std::string tag = marker(receipt(e));
    const auto dir = std::wstring(e.dir) + L"\\";
    const bool legacy = tag == "ok";  // old get.cmd wrote a single "ok" line
    if (!legacy && tag != "menu:" + std::string(e.id, e.id + wcslen(e.id))) return false;
    if (vendor(e)) return plain_path(dir + L"Uninstall.exe");
    if (legacy) return !PathFileExistsW((dir + tag_name).c_str()) && !PathFileExistsW((dir + inventory_name).c_str());
    return marker(dir + tag_name) == tag && plain_path(dir + inventory_name);
}

bool in_use(const Entry &e) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return true;
    PROCESSENTRY32W info{};
    info.dwSize = sizeof info;
    bool busy = false;
    const std::wstring prefix = std::wstring(e.dir) + L"\\";
    for (BOOL more = Process32FirstW(snap, &info); more && !busy; more = Process32NextW(snap, &info)) {
        HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, info.th32ProcessID);
        if (!proc) continue;
        wchar_t exe[MAX_PATH];
        DWORD n = MAX_PATH;
        busy = QueryFullProcessImageNameW(proc, 0, exe, &n) && !StrCmpNIW(exe, prefix.c_str(), static_cast<int>(prefix.size()));
        CloseHandle(proc);
    }
    CloseHandle(snap);
    return busy;
}

bool uninstall_7zip(const Entry &e) {
    const std::wstring exe = std::wstring(e.dir) + L"\\Uninstall.exe";
    if (!plain_path(exe)) return false;
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION proc{};
    // The interactive uninstaller may hand off to a temporary copy of itself.
    if (!CreateProcessW(exe.c_str(), nullptr, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &proc)) return false;
    CloseHandle(proc.hThread);
    WaitForSingleObject(proc.hProcess, INFINITE);
    CloseHandle(proc.hProcess);
    // 7-Zip hands off to Uninst.exe, which lives until the user closes or
    // cancels the dialog. Wait for that child only, never for an unrelated app.
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W info{};
        info.dwSize = sizeof info;
        for (BOOL more = Process32FirstW(snap, &info); more; more = Process32NextW(snap, &info)) {
            if (info.th32ParentProcessID != proc.dwProcessId || lstrcmpiW(info.szExeFile, L"Uninst.exe")) continue;
            if (HANDLE child = OpenProcess(SYNCHRONIZE, FALSE, info.th32ProcessID)) {
                WaitForSingleObject(child, INFINITE);
                CloseHandle(child);
            }
            break;
        }
        CloseHandle(snap);
    }
    return true;
}

// Each portable package is unpacked into its own staging directory first. The
// inventory is only a set of names to match against actual directory entries.
// Never turn a line from a writable receipt into a path to delete.
using Files = std::set<std::wstring>;

bool scan(const std::wstring &root, const std::wstring &prefix, Files &files, std::vector<std::wstring> &dirs) {
    WIN32_FIND_DATAW data{};
    HANDLE h = FindFirstFileW((root + prefix + L"*").c_str(), &data);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;
    bool ok = true;
    do {
        if (!wcscmp(data.cFileName, L".") || !wcscmp(data.cFileName, L"..")) continue;
        if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
            ok = false;
            break;
        }
        const auto name = prefix + data.cFileName;
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            ok = scan(root, name + L"\\", files, dirs);
            if (!ok) break;
            dirs.push_back(name);  // inside out, for removing empty directories
        } else if (name.find(L'\n') != std::wstring::npos || files.size() >= 50000) {
            ok = false;
            break;
        } else files.insert(name);
    } while (FindNextFileW(h, &data));
    ok = ok && GetLastError() == ERROR_NO_MORE_FILES;
    FindClose(h);
    return ok;
}

constexpr DWORD max_inventory = 8 * 1024 * 1024;

bool inventory(const Entry &e, Files &owned) {
    const auto file = std::wstring(e.dir) + L"\\" + inventory_name;
    if (!plain_path(file)) return false;
    HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    const DWORD bytes = GetFileSize(h, nullptr);
    std::wstring list;
    if (bytes && bytes <= max_inventory && bytes % sizeof(wchar_t) == 0) list.resize(bytes / sizeof(wchar_t));
    DWORD got = 0;
    const bool ok = !list.empty() && ReadFile(h, list.data(), bytes, &got, nullptr) && got == bytes;
    CloseHandle(h);
    if (!ok || list.back() != L'\n') return false;
    for (size_t at = 0, next; at < list.size(); at = next + 1) {
        next = list.find(L'\n', at);
        if (next == at || owned.size() >= 50000) return false;
        owned.insert(list.substr(at, next - at));
    }
    return owned.contains(e.exe);
}

bool save_inventory(const std::wstring &dir, const Files &files) {
    std::wstring list;
    for (const auto &name : files) list += name + L"\n";
    if (list.empty() || list.size() > max_inventory / sizeof(wchar_t)) return false;
    HANDLE h = CreateFileW((dir + inventory_name).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    const DWORD bytes = static_cast<DWORD>(list.size() * sizeof(wchar_t));
    DWORD written = 0;
    const bool ok = WriteFile(h, list.data(), bytes, &written, nullptr) && bytes == written;
    return CloseHandle(h) && ok;
}

// Preserve documents, plug-ins and other files added since installation. If a
// new package would take one of their names, leave the running copy untouched.
bool preserve(const Entry &e, const std::wstring &to, const Files &incoming) {
    const std::wstring from = std::wstring(e.dir) + L"\\";
    Files files, owned;
    std::vector<std::wstring> dirs;
    if (!scan(from, L"", files, dirs)) return false;
    const bool legacy = marker(receipt(e)) == "ok" && files.contains(e.exe);
    if (files.contains(e.exe) && !legacy && !inventory(e, owned)) return false;
    for (const auto &name : files) {
        if (name == inventory_name || name == tag_name || owned.contains(name) || (legacy && incoming.contains(name))) continue;
        const auto dest = to + name;
        if (incoming.contains(name)) return false;
        const auto slash = dest.rfind(L'\\');
        if (slash >= to.size()) SHCreateDirectoryExW(nullptr, dest.substr(0, slash).c_str(), nullptr);
        if (!CopyFileW((from + name).c_str(), dest.c_str(), TRUE)) return false;
    }
    return true;
}

bool delete_tree(std::wstring dir) {
    dir.push_back(0);  // double-terminated list
    SHFILEOPSTRUCTW op{};
    op.wFunc = FO_DELETE;
    op.pFrom = dir.c_str();
    op.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT | FOF_NORECURSEREPARSE;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted && !PathFileExistsW(dir.c_str());
}

bool remove_folder(const Entry &e) {
    const std::wstring dir = std::wstring(e.dir) + L"\\";
    Files files, owned;
    std::vector<std::wstring> dirs;
    if (!scan(dir, L"", files, dirs)) return false;
    if (marker(receipt(e)) == "ok") return managed(e) && delete_tree(e.dir);  // old, explicitly confirmed folder removal
    if (!inventory(e, owned) || owned.contains(tag_name) || owned.contains(inventory_name)) return false;
    auto erase = [&](const std::wstring &name) {
        const auto file = dir + name;
        if (GetFileAttributesW(file.c_str()) & FILE_ATTRIBUTE_READONLY) SetFileAttributesW(file.c_str(), FILE_ATTRIBUTE_NORMAL);
        return DeleteFileW(file.c_str()) != FALSE;
    };
    // Keep the executable and both receipts until the other files are gone, so
    // the operation can be retried if a file is busy.
    for (const auto &name : files)
        if (name != e.exe && owned.contains(name) && !erase(name)) return false;
    if (!erase(e.exe) || !erase(inventory_name) || !erase(tag_name)) return false;
    for (const auto &d : dirs) RemoveDirectoryW((dir + d).c_str());
    RemoveDirectoryW(e.dir);  // only succeeds when the program left nothing personal
    return true;
}

std::vector<std::wstring> shortcuts(const Entry &e, bool create = false) {
    std::vector<std::wstring> links;
    const auto target = vendor(e) ? std::wstring(e.dir) + L"\\7zFM.exe" : path(e);
    if (!wcscmp(e.id, L"openssh")) return links;  // a console tool with no links
    for (int folder : {CSIDL_DESKTOPDIRECTORY, CSIDL_PROGRAMS}) {
        wchar_t dir[MAX_PATH];
        if (SHGetFolderPathW(nullptr, folder, nullptr, 0, dir) != S_OK) continue;
        std::wstring file = std::wstring(dir) + L"\\" + e.title + L".lnk", to, place;
        // An existing link with the same name might belong to a different program.
        if (plain_path(file) && leads_somewhere(file, to, place) && !lstrcmpiW(to.c_str(), target.c_str())) {
            links.push_back(file);
        } else if (create && GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND) {
            const auto args = !wcscmp(e.id, L"chrome") ? L"--no-first-run --no-default-browser-check" : nullptr;
            if (make_link(file, target, e.dir, args)) SHChangeNotify(SHCNE_CREATE, SHCNF_PATHW, file.c_str(), nullptr);
        }
    }
    return links;
}

void forget(const Entry &e, const std::vector<std::wstring> &links) {
    for (const auto &link : links)
        if (DeleteFileW(link.c_str())) SHChangeNotify(SHCNE_DELETE, SHCNF_PATHW, link.c_str(), nullptr);
    auto pinned = pins();
    const auto n = pinned.size();
    const auto prefix = std::wstring(e.dir) + L"\\";
    std::erase_if(pinned, [&](const std::wstring &p) {
        if (!StrCmpNIW(p.c_str(), prefix.c_str(), static_cast<int>(prefix.size())) && !PathFileExistsW(p.c_str())) return true;
        if (vendor(e) && !PathFileExistsW(p.c_str()) && StrStrIW(p.c_str(), L"\\Programs\\7-Zip\\") &&
            !lstrcmpiW(PathFindExtensionW(p.c_str()), L".lnk")) return true;
        for (const auto &link : links)
            if (!lstrcmpiW(p.c_str(), link.c_str())) return true;
        return false;
    });
    if (pinned.size() != n) {
        set_pins(pinned);
        if (HWND w = FindWindowW(L"PntStart", nullptr)) PostMessageW(w, start::kPinned, 0, 0);
    }
    if (!vendor(e)) RegDeleteKeyW(HKEY_CURRENT_USER, ours(e).c_str());
    DeleteFileW(receipt(e).c_str());
}

}  // namespace

int check_install(const wchar_t *id) {
    const Entry *e = entry(id);
    if (!e) return 1;
    const DWORD attr = GetFileAttributesW(e->dir);
    if (attr != INVALID_FILE_ATTRIBUTES) {
        if (!(attr & FILE_ATTRIBUTE_DIRECTORY) || (attr & FILE_ATTRIBUTE_REPARSE_POINT) || in_use(*e)) return 1;
        if (PathFileExistsW(path(*e).c_str())) return managed(*e) ? 0 : 1;
        // A previous uninstall can have left user files. Only a disjoint
        // package may be installed beside them (see preserve).
        return !vendor(*e) && !ordinary(*e) && !PathFileExistsW((std::wstring(e->dir) + L"\\" + tag_name).c_str()) &&
               !PathFileExistsW((std::wstring(e->dir) + L"\\" + inventory_name).c_str()) ? 0 : 1;
    }
    const DWORD err = GetLastError();
    return (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) && !ordinary(*e) ? 0 : 1;
}

int activate(const wchar_t *id) {
    const Entry *e = entry(id);
    if (!e || vendor(*e) || check_install(id)) return 1;
    const auto stage = std::wstring(L"C:\\ProgramData\\PocketNT\\") + id + L".new";
    const auto to = stage + L"\\";
    const auto backup = std::wstring(e->dir) + L".paddesk-old";
    const std::wstring destination(e->dir);
    if (!plain_path(destination.substr(0, destination.rfind(L'\\')), true) || !plain_path(to + e->exe) ||
        PathFileExistsW(backup.c_str())) return 1;
    Files incoming;
    std::vector<std::wstring> dirs;
    if (!scan(to, L"", incoming, dirs) || !incoming.contains(e->exe) ||
        incoming.contains(inventory_name) || incoming.contains(tag_name) || !save_inventory(to, incoming)) return 1;
    const bool existing = PathFileExistsW(e->dir);
    if (existing && (!preserve(*e, to, incoming) || !MoveFileW(e->dir, backup.c_str()))) return 1;
    if (!MoveFileW(stage.c_str(), e->dir)) {
        if (existing) MoveFileW(backup.c_str(), e->dir);
        return 1;
    }
    if (existing) delete_tree(backup);
    return 0;
}

int record(const wchar_t *id) {
    const Entry *e = entry(id);
    if (!e || !managed(*e)) return 1;
    if (vendor(*e)) return 0;
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
    shortcuts(*e, true);
    if (com) CoUninitialize();
    const auto subkey = ours(*e);
    const DWORD yes = 1;
    for (const wchar_t *name : {L"NoModify", L"NoRepair"})
        if (RegSetKeyValueW(HKEY_CURRENT_USER, subkey.c_str(), name, REG_DWORD, &yes, sizeof yes) != ERROR_SUCCESS) return 1;
    auto put = [&](const wchar_t *name, const std::wstring &s) {
        return RegSetKeyValueW(HKEY_CURRENT_USER, subkey.c_str(), name, REG_SZ, s.c_str(),
                               static_cast<DWORD>((s.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
    };
    return put(L"UninstallString", std::wstring(L"\"C:\\Windows\\System32\\pntshell.exe\" uninstall ") + id) &&
           put(L"DisplayIcon", path(*e)) && put(L"InstallLocation", e->dir) && put(L"DisplayName", e->title) ? 0 : 1;
}

int remove(const wchar_t *id, bool ask) {
    const Entry *e = entry(id);
    if (!e) return 1;
    auto fail = [&]() {
        MessageBoxW(nullptr, text_of(Text::RemoveFailed), e->title, MB_OK | MB_ICONWARNING);
        return 1;
    };
    if (!managed(*e)) return fail();
    if (ask && !vendor(*e)) {
        const auto question = marker(receipt(*e)) == "ok" ? Text::RemoveFolder : Text::RemoveProgram;
        const auto text = std::wstring(text_of(question)) + L"\n\n" + e->dir;
        if (MessageBoxW(nullptr, text.c_str(), e->title, MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) return 1;
    }
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
    const auto links = shortcuts(*e);
    bool ok = managed(*e) && !in_use(*e) && (vendor(*e) ? uninstall_7zip(*e) : remove_folder(*e));
    if (ok && !PathFileExistsW(path(*e).c_str())) forget(*e, links);
    else if (ok && !vendor(*e)) ok = false;  // 7-Zip may have been cancelled
    if (com) CoUninitialize();
    if (!ok) return fail();
    return 0;
}

}  // namespace programs
