#pragma once
#include "ports.hpp"
#include "adapters/platform/storage.hpp"
#include "adapters/platform/trust.hpp"
#include "adapters/network.hpp"
namespace sa {
struct Services {
    MetadataGet get;
    std::function<QByteArray(const Release &, QString, Snapshot &, Publish,
                             const std::atomic_bool &)>
        transfer;
    std::function<bool(QString, QString, QString, bool)> start;
    std::function<qint64(QString)> space;
};
Work workflow(QString source, StoragePaths paths = nativeStorage(),
              EvidenceStore evidence = nativeEvidence(), Preferences prefs = {},
              Services services = {});
} // namespace sa
