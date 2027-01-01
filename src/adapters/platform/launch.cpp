#include "adapters/io.hpp"
namespace sa {
QString executable() {
#ifdef Q_OS_WIN
    return "gta_sa.exe";
#elif defined(Q_OS_MACOS)
    return "gtasa-pc.app/Contents/MacOS/gtasa-pc";
#else
    return "gta_sa";
#endif
}
QString platform() {
    auto cpu = QSysInfo::currentCpuArchitecture();
#ifdef Q_OS_WIN
    return cpu == "x86_64" ? "windows-x64" : "windows-x86";
#elif defined(Q_OS_MACOS)
    return "macos-universal";
#else
    return "linux-" + (cpu == "x86_64"  ? QString("x86-64")
                       : cpu == "arm64" ? QString("aarch64")
                                        : cpu);
#endif
}
bool launch(QString root, QString exe, QString source, bool windowed) {
    if (!QDir::isAbsolutePath(source) || !QFileInfo(source).isDir() ||
        QFileInfo(source).canonicalFilePath() != source || root == source)
        return false;
    QFileInfo file(root + "/" + exe);
    if (!safeName(exe) || !file.isFile() || !file.isExecutable() ||
        file.canonicalFilePath() != file.absoluteFilePath())
        return false;
    QProcess child;
    child.setProgram(file.absoluteFilePath());
    child.setWorkingDirectory(source);
    auto env = QProcessEnvironment::systemEnvironment();
    env.remove("GTASA_DATA");
    if (windowed)
        env.insert("GTASA_PORT_WINDOWED", "1");
    child.setProcessEnvironment(env);
#ifndef Q_OS_WIN
    child.setArguments({"--data", source});
#endif
    return child.startDetached();
}
} // namespace sa
