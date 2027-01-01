#pragma once

#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace gpu {

// The GPU processes of several programs can save to the same cache. Give each
// writer its own file in that directory and publish only a complete write.
inline bool write_pipeline_cache(const std::string& path, const std::vector<uint8_t>& data) {
    std::string tmp = path + ".tmp.XXXXXX";
    int fd = mkostemp(tmp.data(), O_CLOEXEC);
    if (fd < 0) return false;
    size_t at = 0;
    while (at < data.size()) {
        ssize_t n = write(fd, data.data() + at, data.size() - at);
        if (n > 0) at += size_t(n);
        else if (n == 0 || errno != EINTR) break;
    }
    if (close(fd) == 0 && at == data.size() && rename(tmp.c_str(), path.c_str()) == 0) return true;
    unlink(tmp.c_str());
    return false;
}

}  // namespace gpu
