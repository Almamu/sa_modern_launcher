#pragma once
#include "release.hpp"
#include <memory>
#include <vector>
namespace sa {
// Empty tag follows Latest. A copy choice never goes into preferences.
struct Choice {
    std::string tag, digest;
    bool operator==(const Choice &) const = default;
};
enum class NotesStatus { Loading, Published, Empty, Cached, Failed };
struct Notes {
    std::string body, published, updated;
    NotesStatus status = NotesStatus::Loading;
};
struct Candidate {
    Release release;
    bool installed = false, saved = false, remote = false;
    std::shared_ptr<const Notes> notes;
    bool download() const { return remote && !installed && !saved; }
};
struct Installed {
    Release release;
    std::string fingerprint;
    bool intact = false;
};
struct HomeInventory {
    Installed installed;
    std::vector<Candidate> candidates;
    std::vector<std::string> builds;
    bool complete = false;
};
struct Home {
    uint64_t context = 0, catalog = 0, selection = 0;
    std::shared_ptr<const HomeInventory> inventory;
    Choice choice;
    std::vector<Candidate> rows, copies;
    Candidate target;
    std::string published, sourceIdentity, rootIdentity;
    bool managedUpdates = false, offline = false, modified = false, reset = false, pending = false,
         retryAttempt = false, saveFailed = false;
    bool playable() const {
        return !pending && !target.release.tag.empty() &&
               (copies.empty() || !choice.digest.empty());
    }
};
void resolve(Home &);
} // namespace sa
