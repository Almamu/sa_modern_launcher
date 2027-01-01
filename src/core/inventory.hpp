#pragma once
#include "release.hpp"
#include <cstdint>
#include <map>
#include <string>
namespace sa {
struct Entry {
    std::string digest;
    uint64_t size = 0;
    bool executable = false, required = true;
    std::string linkTarget;
    unsigned mode = 0;
};
using Inventory = std::map<std::string, Entry>;
enum class Evidence { Unverified, Session, Protected };
struct LibraryEntry {
    Release release;
    std::string path, sums, digest, importedMetadata;
    Evidence evidence = Evidence::Unverified;
};
struct Receipt {
    unsigned schema;
    std::string tag, platform, archive;
    Inventory files;
    std::string rootIdentity, transactionId, inventoryDigest;
};
} // namespace sa
