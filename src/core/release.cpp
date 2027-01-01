#include "transfer.hpp"
#include "release.hpp"
#include <charconv>
namespace sa {
std::optional<Version> version(std::string tag) {
    if (!tag.starts_with("v"))
        return {};
    Version parts{};
    const char *begin = tag.data() + 1, *end = tag.data() + tag.size();
    for (int i = 0; i < 3; i++) {
        auto [ptr, ec] = std::from_chars(begin, end, parts[i]);
        if (ec != std::errc{} || (ptr - begin > 1 && *begin == '0'))
            return {};
        if (i == 2) {
            if (ptr != end)
                return {};
        } else {
            if (ptr == end || *ptr != '.')
                return {};
            begin = ptr + 1;
        }
    }
    return parts;
}
} // namespace sa
namespace sa {
std::optional<Release> offlineRelease(const std::vector<Release> &verified, const std::string &host,
                                      const std::string &installed) {
    std::optional<Release> best;
    for (const auto &candidate : verified) {
        if (candidate.platform != host || !candidate.numeric() ||
            (!installed.empty() && candidate.tag != installed))
            continue;
        if (!best || candidate.numeric() > best->numeric())
            best = candidate;
    }
    return best;
}
} // namespace sa
