// Host test: c++ -std=c++20 tests/android/gpu_cache.cpp -o build/gpu_cache && build/gpu_cache
#include "../../driver/gpu/pipeline_cache.hpp"

#include <signal.h>
#include <sys/resource.h>
#include <sys/wait.h>

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>

#ifdef NDEBUG
#error Run this test with assertions enabled.
#endif

using gpu::write_pipeline_cache;

static std::vector<uint8_t> sample(unsigned id) {
    return std::vector<uint8_t>(65536 + 1234 * id, id);
}

static std::vector<uint8_t> read_cache(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

int main() {
    std::string dir = std::filesystem::temp_directory_path() / "pntgpu-XXXXXX";
    assert(mkdtemp(dir.data()));
    const auto path = dir + "/cache";
    const auto previous = sample(0);
    assert(write_pipeline_cache(path, previous));

    // Simulate a partial write without filling the filesystem.
    pid_t child = fork();
    assert(child >= 0);
    if (!child) {
        signal(SIGXFSZ, SIG_IGN);
        rlimit limit{512, 512};
        if (setrlimit(RLIMIT_FSIZE, &limit)) _exit(2);
        _exit(write_pipeline_cache(path, sample(1)) ? 1 : 0);
    }
    int status;
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && !WEXITSTATUS(status));
    assert(read_cache(path) == previous);

    // Readers must see one complete file while several processes replace it.
    constexpr unsigned writers = 4;
    for (unsigned id = 1; id <= writers; ++id) {
        child = fork();
        assert(child >= 0);
        if (!child) {
            auto data = sample(id);
            for (int n = 0; n < 32; ++n)
                if (!write_pipeline_cache(path, data)) _exit(1);
            _exit(0);
        }
    }
    for (unsigned left = writers; left;) {
        const auto data = read_cache(path);
        assert(!data.empty() && data.front() <= writers && data == sample(data.front()));
        pid_t done = waitpid(-1, &status, WNOHANG);
        assert(done >= 0);
        if (done) {
            assert(WIFEXITED(status) && !WEXITSTATUS(status));
            --left;
        }
    }
    const auto last = read_cache(path);
    assert(!last.empty() && last.front() > 0 && last.front() <= writers && last == sample(last.front()));
    assert(unlink(path.c_str()) == 0);
    assert(rmdir(dir.c_str()) == 0);  // no leftover temporary files
}
