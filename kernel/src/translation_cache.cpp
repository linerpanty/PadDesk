#include "translation_cache.hpp"

#include "cpu.hpp"
#include "fs.hpp"
#include "image.hpp"
#include "log.hpp"
#include "vm.hpp"

namespace pn {

void discard_translation(ucontext_t* uc, u64 fault_pc) {
#ifdef __aarch64__
    if (!g_ec && !g_wow) return;
    auto& as = AddressSpace::get();
    unsigned removed = 0;
    auto discard = [&](const std::shared_ptr<Section>& s) {
        if (s && s->translated && discard_cache_entry(fs_root(), s->host_path, s->fd)) ++removed;
    };
    for (const u64 at : {fault_pc, uc_pc(uc), static_cast<u64>(uc->uc_mcontext.regs[30])}) {
        if (at < 0x10000 || at >= as.limit()) continue;
        auto s = as.section_at(at);
        if (!s) continue;
        if (s->translated) discard(s);
        else if (s->image) {
            // When the translator itself failed the offending entry is unknown.
            // Only consider the cache files still mapped by this process.
            const auto path = upcase(s->nt_path);
            if (path.ends_with(u"\\SYSTEM32\\XTAJIT64.DLL") || path.ends_with(u"\\SYSTEM32\\XTAJIT.DLL")) {
                for (const auto& mapped : as.sections()) discard(mapped);
                break;
            }
        }
    }
    if (removed) logf("[translation] rebuilding %u mapped cache file(s) on next launch", removed);
#endif
}

}  // namespace pn
