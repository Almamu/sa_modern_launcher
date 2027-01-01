#pragma once
#include "release.hpp"
#include <vector>
namespace sa {
std::optional<Release> offlineRelease(const std::vector<Release> &, const std::string &host,
                                      const std::string &installed);
enum class TransferKind { Import, ExportArchives, Migrate, ExportPortable };
enum class Publication { Draft, Staging, Verified, Published, Cancelled, Failed };
struct Transfer {
    TransferKind kind;
    std::string id, destination, destinationIdentity;
    std::vector<Release> selected, verified;
    uint64_t required = 0, completed = 0;
    Publication status = Publication::Draft;
};
} // namespace sa
