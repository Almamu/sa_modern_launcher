#include "trust.hpp"
#include <QtCore>
#ifdef Q_OS_WIN
#include <windows.h>
#include <wincred.h>
#elif defined(Q_OS_MACOS)
#include <Security/Security.h>
#endif

namespace sa {
static QByteArray sha(const QByteArray &bytes) {
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
}
QString revisionKey(QString name, QString digest) {
    return "archive/" + digest + "/" + name;
}
bool EvidenceStore::matchesInventory(QString name, QString digest, const QByteArray &proof) const {
    if (proof.size() != 64)
        return false;
    const auto record = read(revisionKey(name, digest));
    // Schema 1 stored one proof per filename. Never overwrite this legacy evidence.
    return record.isEmpty() ? matches(name, proof) : record == proof;
}
QByteArray inventoryProof(QString identity, QString digest, QJsonObject files) {
    if (identity.isEmpty() || digest.size() != 64 || files.isEmpty())
        return {};
    // QJsonObject keys are sorted. Including each complete record binds modes and links.
    return sha(
        QJsonDocument(QJsonArray{1, identity, digest, files}).toJson(QJsonDocument::Compact));
}
static QByteArray credential(QString id, QByteArray value = {}) {
    const auto device = QSysInfo::machineUniqueId();
    if (device.isEmpty())
        return {};
    auto name = QByteArray("sa_modern/") + sha(device.toHex() + "/" + id.toUtf8());
#ifdef Q_OS_WIN
    auto key = QString::fromLatin1(name).toStdWString();
    if (value.isEmpty()) {
        PCREDENTIALW item = nullptr;
        if (!CredReadW(key.c_str(), CRED_TYPE_GENERIC, 0, &item))
            return {};
        QByteArray result(reinterpret_cast<char *>(item->CredentialBlob), item->CredentialBlobSize);
        CredFree(item);
        return result;
    }
    CREDENTIALW item{};
    item.Type = CRED_TYPE_GENERIC;
    item.TargetName = key.data();
    item.Persist = CRED_PERSIST_LOCAL_MACHINE;
    item.CredentialBlobSize = DWORD(value.size());
    item.CredentialBlob = reinterpret_cast<LPBYTE>(value.data());
    if (CredWriteW(&item, 0))
        return value;
#elif defined(Q_OS_MACOS)
    // The file-based macOS keychain may prompt to create a login keychain
    // during SecItemAdd even with kSecUseAuthenticationUIFail. Keep that
    // process-wide setting noninteractive only for the duration of this call.
    static QMutex keychainMutex;
    QMutexLocker lock(&keychainMutex);
    Boolean allowed = false;
    if (SecKeychainGetUserInteractionAllowed(&allowed) != errSecSuccess ||
        SecKeychainSetUserInteractionAllowed(false) != errSecSuccess)
        return {};
    auto restore = qScopeGuard([&] { SecKeychainSetUserInteractionAllowed(allowed); });
    auto query = CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks,
                                           &kCFTypeDictionaryValueCallBacks);
    auto account = QString::fromLatin1(name).toCFString();
    auto release = qScopeGuard([&] {
        CFRelease(query);
        CFRelease(account);
    });
    CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(query, kSecAttrService, CFSTR("sa_modern"));
    CFDictionarySetValue(query, kSecAttrAccount, account);
    CFDictionarySetValue(query, kSecAttrSynchronizable, kCFBooleanFalse);
    CFDictionarySetValue(query, kSecUseAuthenticationUI, kSecUseAuthenticationUIFail);
    if (value.isEmpty()) {
        CFDictionarySetValue(query, kSecReturnData, kCFBooleanTrue);
        CFTypeRef result = nullptr;
        if (SecItemCopyMatching(query, &result) != errSecSuccess)
            return {};
        auto bytes = QByteArray::fromCFData(static_cast<CFDataRef>(result));
        CFRelease(result);
        return bytes;
    }
    auto data = value.toCFData();
    auto cleanup = qScopeGuard([&] { CFRelease(data); });
    CFDictionarySetValue(query, kSecValueData, data);
    CFDictionarySetValue(query, kSecAttrAccessible, kSecAttrAccessibleWhenUnlockedThisDeviceOnly);
    if (SecItemAdd(query, nullptr) == errSecSuccess)
        return value;
#else
    // Fail closed on hosts without the Secret Service client or a local session bus.
    const auto tool =
        QStandardPaths::findExecutable("secret-tool", {"/usr/bin", "/run/current-system/sw/bin"});
    if (tool.isEmpty() || qEnvironmentVariableIsEmpty("DBUS_SESSION_BUS_ADDRESS"))
        return {};
    QProcess process;
    QStringList args = value.isEmpty()
                           ? QStringList{"lookup"}
                           : QStringList{"store", "--label=sa_modern release verification"};
    args << "application" << "sa_modern" << "reference" << QString::fromLatin1(name);
    process.start(tool, args);
    if (!value.isEmpty())
        process.write(value);
    process.closeWriteChannel();
    if (!process.waitForFinished(3000)) {
        process.kill();
        process.waitForFinished();
        return {};
    }
    if (process.exitStatus() == QProcess::NormalExit && !process.exitCode())
        return value.isEmpty() ? process.readAllStandardOutput().trimmed() : value;
#endif
    return {};
}
EvidenceStore nativeEvidence() {
    // One session is shared by the workflow and transfer dialogs. This memory
    // disappears when the process exits, including when a keyring is locked.
    struct Cache {
        QMutex mutex;
        QHash<QString, QByteArray> entries;
    };
    auto cache = std::make_shared<Cache>();
    return {[cache](QString key) {
                {
                    QMutexLocker lock(&cache->mutex);
                    if (cache->entries.contains(key))
                        return cache->entries.value(key);
                }
                return credential(key);
            },
            [cache](QString key, QByteArray value) {
                if (value.isEmpty())
                    return false;
                {
                    QMutexLocker lock(&cache->mutex);
                    cache->entries.insert(key, value);
                }
                credential(key, value);
                return true;
            }};
}
} // namespace sa
