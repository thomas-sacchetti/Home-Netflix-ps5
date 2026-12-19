#include "transfer.hpp"
#include <limits>
#if defined(HN_SDK_STATFS)
#include <sys/param.h>
#include <sys/mount.h>
#else
#include <sys/statvfs.h>
#endif

namespace hn {

Space probeSpace(const std::string& root) {
    if (root.empty() || root.front() != '/' || root.find('\0') != std::string::npos)
        return {};
#if defined(HN_SDK_STATFS)
    struct statfs info {};
    if (statfs(root.c_str(), &info) != 0 || info.f_bavail < 0) return {};
    const Bytes unit = info.f_bsize;
    const bool read_only = (info.f_flags & MNT_RDONLY) != 0;
#else
    struct statvfs info {};
    if (statvfs(root.c_str(), &info) != 0) return {};
    const Bytes unit = info.f_frsize ? info.f_frsize : info.f_bsize;
    const bool read_only = (info.f_flag & ST_RDONLY) != 0;
#endif
    const Bytes blocks = info.f_bavail;
    if (!unit || blocks > std::numeric_limits<Bytes>::max() / unit) return {};
    return {blocks * unit, read_only};
}

} // namespace hn
