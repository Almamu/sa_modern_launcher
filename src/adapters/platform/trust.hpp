#pragma once
#include <QJsonObject>
#include <functional>
namespace sa {
struct EvidenceStore {
    std::function<QByteArray(QString)> read;
    std::function<bool(QString, QByteArray)> save;
    bool matches(const QString &id, const QByteArray &value) const {
        return !id.isEmpty() && value.size() == 64 && read(id) == value;
    }
    bool remember(const QString &id, const QByteArray &value) const {
        return !id.isEmpty() && value.size() == 64 && save(id, value) && matches(id, value);
    }
};
QByteArray inventoryProof(QString identity, QString digest, QJsonObject files);
EvidenceStore nativeEvidence();
} // namespace sa
