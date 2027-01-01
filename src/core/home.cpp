#include "home.hpp"
#include <algorithm>
#include <map>
#include <tuple>

namespace sa {
void resolve(Home &home) {
    const auto &inventory = *home.inventory;
    const auto &installed = inventory.installed;
    home.offline = !inventory.complete;
    home.target = {};
    home.published.clear();
    home.rows.clear();
    home.copies.clear();
    std::map<Version, std::vector<Candidate>, std::greater<>> groups;
    auto rank = [&](const Candidate &c) {
        return std::tuple{
            !c.installed, !c.saved,
            std::find(inventory.builds.begin(), inventory.builds.end(), c.release.platform)};
    };
    auto add = [&](Candidate c) {
        auto &r = c.release;
        if (!r.numeric() || std::get<2>(rank(c)) == inventory.builds.end() ||
            (!c.saved && !c.installed && (!inventory.complete || !c.remote)))
            return;
        auto &group = groups[*r.numeric()];
        for (auto &old : group) {
            if (old.release.platform != r.platform || old.release.digest != r.digest)
                continue;
            if (c.remote) {
                old.release = r;
                old.remote = true;
            }
            if (c.notes && (!old.notes || c.remote))
                old.notes = c.notes;
            old.saved |= c.saved;
            old.installed |= c.installed;
            return;
        }
        group.push_back(c);
    };
    if (installed.intact)
        add({installed.release, true});
    for (auto &c : inventory.candidates)
        add(c);
    for (auto &[number, group] : groups) {
        std::stable_sort(group.begin(), group.end(),
                         [&](const auto &a, const auto &b) { return rank(a) < rank(b); });
        if (home.published.empty() &&
            std::any_of(group.begin(), group.end(), [](auto &c) { return c.remote; }))
            home.published = group.front().release.tag;
        home.rows.push_back(group.front());
    }
    auto tag = home.choice.tag;
    const auto &prior = installed.release;
    if (tag.empty()) {
        tag = home.published;
        if (prior.numeric() && (tag.empty() || prior.numeric() > version(tag)))
            tag = prior.tag;
        if (tag.empty() && !home.rows.empty())
            tag = home.rows.front().release.tag;
    }
    if (!version(tag) || !groups.contains(*version(tag)))
        return;
    auto &group = groups.at(*version(tag));
    auto &first = group.front();
    // An implicit repair must match the original build and bytes.
    if (home.choice.tag.empty() && !installed.intact && prior.tag == tag &&
        (home.offline || home.published != tag)) {
        auto match = std::find_if(group.begin(), group.end(), [&](auto &c) {
            return c.saved && c.release.platform == prior.platform &&
                   c.release.digest == prior.digest;
        });
        if (match != group.end())
            home.target = *match;
        return;
    }
    home.target = first;
    for (auto &c : group)
        if (c.release.platform == first.release.platform)
            home.copies.push_back(c);
    if (home.copies.size() < 2) {
        home.copies.clear();
        home.choice.digest.clear();
        return;
    }
    for (auto &c : home.copies)
        if (!home.choice.digest.empty() && c.release.digest == home.choice.digest) {
            home.target = c;
            return;
        }
    home.choice.digest.clear();
}
} // namespace sa
