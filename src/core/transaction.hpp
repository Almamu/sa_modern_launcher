#pragma once
#include "inventory.hpp"
#include <map>
#include <string>
namespace sa {
// Paths are relative to the captured root. An empty prior digest means create.
// The receipt is journaled as a file so it rolls back with the inventory.
struct Change {
    std::string before, after;
    enum class Step { Planned, Saved, Installed } step = Step::Planned;
};
struct Transaction {
    std::string id, root;
    std::string rootIdentity;
    Receipt previous{};
    Inventory target;
    std::map<std::string, Change> files;
    bool committed = false;
    static std::string backupPath(const std::string &path) {
        return ".sa_modern_launcher/backup/" + path;
    }
};
} // namespace sa
