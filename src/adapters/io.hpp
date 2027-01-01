#pragma once
#include "core/session.hpp"
#include <QtCore>
namespace sa {
inline QString q(const std::string &s) { return QString::fromStdString(s); }
inline constexpr auto bundleLink = "gtasa-pc.app/Contents/Frameworks/libSDL3.dylib";
inline constexpr auto linkTarget = "libSDL3.0.dylib";
void createOutput(QFile &, QString root, QString path);
void finishOutput(QFile &, bool executable);
#ifdef Q_OS_MACOS
void createBundleLink(QString root, QString path);
#endif
QString hashFile(QString path);
bool safeName(QString name);
QString assetName(QString tag, QString platform);
Release discoverAppleSilicon(QJsonObject metadata);
Release discover(QJsonObject metadata, QString platform);
bool launch(QString root, QString executable, QString source, bool windowed = false);
QJsonObject unpack(QString file, QString name, QString dest = {},
                   const std::atomic_bool *stop = nullptr, QString root = {},
                   QString expected = {});
QString expectedDigest(QByteArray sums, QString name);
QJsonObject readJson(QString file);
void saveJson(QString file, QJsonObject data);
QString executable();
QString platform();
} // namespace sa
