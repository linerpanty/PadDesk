#include "../../kernel/src/translation_cache.hpp"

#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>

using pn::discard_cache_entry;
using pn::TranslationFault;
namespace fs = std::filesystem;

int main() {
    const TranslationFault fault{0xC0000005, 0x123400};
    assert(fault.for_exit(0xC0000005) == fault.address);
    assert(!fault.for_exit(0) && !fault.for_exit(0xC0000006));
    for (pn::NTSTATUS code : {1u, 0xC000013Au, 0xFFFFFFFFu})
        assert(!(TranslationFault{code, 123}.for_exit(code)));

    char dir[] = "/tmp/paddesk-xta-XXXXXX";
    assert(mkdtemp(dir));
    const fs::path root(dir), cache = root / "Windows" / "XtaCache", file = cache / "app.cache";
    fs::create_directories(cache);
    std::ofstream(file) << "old";
    int fd = open(file.c_str(), O_RDONLY);
    assert(fd >= 0);
    fs::rename(file, cache / "previous");
    std::ofstream(file) << "new";
    fs::create_symlink("previous", cache / "alias");
    assert(!discard_cache_entry(root, file, fd)); // replaced since the mapping
    assert(!discard_cache_entry(root, cache / "alias", fd));
    assert(!discard_cache_entry(root, cache / "../XtaCache/previous", fd));
    assert(!discard_cache_entry(root, cache / "previous", -1));
    assert(discard_cache_entry(root, cache / "previous", fd));
    close(fd);
    assert(!fs::exists(cache / "previous") && fs::is_symlink(cache / "alias"));
    assert(fs::exists(file));

    fs::rename(cache, root / "external");
    fs::create_directory_symlink(root / "external", cache);
    fd = open(file.c_str(), O_RDONLY);
    assert(fd >= 0);
    assert(!discard_cache_entry(root, root / "external" / "app.cache", fd));
    assert(!discard_cache_entry(root, file, fd));
    assert(fs::exists(file));
    close(fd);
    fs::remove_all(root);
}
