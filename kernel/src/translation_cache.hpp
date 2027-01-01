// A Windows translator cache entry can be rebuilt on the next launch. Never
// remove an unrelated file or a replacement installed by a later translation.
#pragma once

#include <fcntl.h>
#include <sys/stat.h>
#include <ucontext.h>
#include <unistd.h>

#include "nt.hpp"

namespace pn {

inline bool discard_cache_entry(const std::string& root, const std::string& path, int mapped_fd) {
    const std::string prefix = root + "/Windows/XtaCache/";
    if (root.empty() || !path.starts_with(prefix) || mapped_fd < 0) return false;
    const auto name = path.substr(prefix.size());
    if (name.empty() || name[0] == '.' || name.find('/') != name.npos || name.find('\0') != name.npos) return false;
    constexpr int flags = O_DIRECTORY | O_RDONLY | O_NOFOLLOW | O_CLOEXEC;
    const int windows = open((root + "/Windows").c_str(), flags);
    if (windows < 0) return false;
    const int dir = openat(windows, "XtaCache", flags);
    close(windows);
    if (dir < 0) return false;
    struct stat mapped{}, current{};
    const bool removed = fstat(mapped_fd, &mapped) == 0 && fstatat(dir, name.c_str(), &current, AT_SYMLINK_NOFOLLOW) == 0 &&
                         S_ISREG(current.st_mode) && current.st_dev == mapped.st_dev && current.st_ino == mapped.st_ino &&
                         unlinkat(dir, name.c_str(), 0) == 0;
    close(dir);
    return removed;
}

// The exception being dispatched on this thread, until the program handles it.
struct TranslationFault {
    NTSTATUS code = 0;
    u64 address = 0;
    u64 for_exit(NTSTATUS status) const {
        return status == code && status >= 0x80000000u && status < 0xFFFF0000u && status != 0xC000013A ? address : 0;
    }
};
inline thread_local TranslationFault translation_fault;
void discard_translation(ucontext_t* uc, u64 fault_pc);

}  // namespace pn
