#pragma once
#include "ports.hpp"
#include "adapters/platform/storage.hpp"
#include "adapters/platform/trust.hpp"
namespace sa {
Work workflow(QString source, StoragePaths paths = nativeStorage(),
              EvidenceStore evidence = nativeEvidence(), Preferences prefs = {});
}
