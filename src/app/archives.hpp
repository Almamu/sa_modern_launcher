#pragma once
#include "adapters/transfer.hpp"
#include <QWidget>
namespace sa {
void manageArchives(QWidget *, const StoragePaths &, EvidenceStore, bool directImport = false);
}
