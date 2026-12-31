#include "AppSettings.h"

#include "build/EmulatorRunner.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace {
constexpr int kMaxRecentProjects = 10;

// Baked in by CMake from AMIGAIDE_TOOLCHAIN_ROOT. Only used when the IDE is
// running from a build tree, where there is no toolchain above it to find.
QString compiledInToolchainRoot()
{
#ifdef AMIGAIDE_DEFAULT_TOOLCHAIN_ROOT
    return QStringLiteral(AMIGAIDE_DEFAULT_TOOLCHAIN_ROOT);
#else
    return QDir::homePath() + QStringLiteral("/Dev/AmiDevIDE/toolchain");
#endif
}

QString defaultToolchainRoot()
{
    const QString detected = AppSettings::detectToolchainRoot();
    return detected.isEmpty() ? compiledInToolchainRoot() : detected;
}
}

bool AppSettings::looksLikeToolchain(const QString &dir)
{
    if (dir.isEmpty())
        return false;
    const QString vc = dir + QStringLiteral("/bin/vc");
    return QFileInfo::exists(vc) || QFileInfo::exists(vc + QStringLiteral(".exe"));
}

bool AppSettings::looksLikeAce(const QString &dir)
{
    if (dir.isEmpty())
        return false;
    const QString ace = dir + QStringLiteral("/bin/ace");
    return (QFileInfo::exists(ace) || QFileInfo::exists(ace + QStringLiteral(".exe")))
        && QFileInfo(dir + QStringLiteral("/sdk/ACE")).isDir();
}

bool AppSettings::looksLikeEvo(const QString &dir)
{
    return !dir.isEmpty() && QFileInfo(dir + QStringLiteral("/Bin/EVO")).isFile()
        && QFileInfo(dir + QStringLiteral("/Modules")).isDir();
}

QString AppSettings::detectToolchainRoot()
{
    // amigaide is deployed into <toolchain>/bin, so walking up from the
    // executable finds the tree it belongs to. Four levels covers the macOS
    // bundle case, <toolchain>/bin/AmigaIDE.app/Contents/MacOS/amigaide.
    QDir dir(QCoreApplication::applicationDirPath());
    for (int up = 0; up < 5; ++up) {
        if (looksLikeToolchain(dir.absolutePath()))
            return dir.absolutePath();
        if (!dir.cdUp())
            break;
    }
    return {};
}

QStringList AppSettings::migrateStaleSettings()
{
    QSettings s;
    QStringList changes;

    const QString storedRoot = s.value(QStringLiteral("toolchain/root")).toString();
    const QString detected = detectToolchainRoot();

    if (!storedRoot.isEmpty() && !looksLikeToolchain(storedRoot)) {
        if (!detected.isEmpty()) {
            s.setValue(QStringLiteral("toolchain/root"), detected);
            changes << QObject::tr("Toolchain moved: %1 no longer exists, now using %2")
                           .arg(storedRoot, detected);
        } else {
            changes << QObject::tr("Toolchain not found at %1 — set it under "
                                   "Options ▸ Settings").arg(storedRoot);
        }
    }

    const QString root = toolchainRoot();

    const QString ace = s.value(QStringLiteral("toolchain/aceRoot")).toString();
    if (!ace.isEmpty() && !looksLikeAce(ace)) {
        s.remove(QStringLiteral("toolchain/aceRoot"));
        changes << QObject::tr("ACE BASIC not found at %1 -- using the one in the toolchain")
                       .arg(ace);
    }

    const QString evo = s.value(QStringLiteral("toolchain/evoRoot")).toString();
    if (!evo.isEmpty() && !looksLikeEvo(evo)) {
        s.remove(QStringLiteral("toolchain/evoRoot"));
        changes << QObject::tr("E-VO not found at %1 -- using the one in the toolchain").arg(evo);
    }
    const QString vamos = s.value(QStringLiteral("toolchain/vamos")).toString();
    if (!vamos.isEmpty() && !QFileInfo(vamos).isExecutable()) {
        s.remove(QStringLiteral("toolchain/vamos"));
        changes << QObject::tr("vamos not found at %1 -- looking for it again").arg(vamos);
    }

    const QString make = s.value(QStringLiteral("toolchain/make")).toString();
    if (QFileInfo(make).isAbsolute() && !QFileInfo(make).isExecutable()) {
        s.remove(QStringLiteral("toolchain/make"));
        changes << QObject::tr("make not found at %1 -- looking for it again").arg(make);
    }

    const QString amivcs = s.value(QStringLiteral("vcs/amivcs")).toString();
    if (!amivcs.isEmpty() && !QFileInfo(amivcs).isExecutable()) {
        s.remove(QStringLiteral("vcs/amivcs"));
        changes << QObject::tr("amivcs not found at %1 -- version control looks for it again")
                       .arg(amivcs);
    }
    const QString amivcsGui = s.value(QStringLiteral("vcs/amivcsGui")).toString();
    if (!amivcsGui.isEmpty() && !QFileInfo(amivcsGui).isExecutable()) {
        s.remove(QStringLiteral("vcs/amivcsGui"));
        changes << QObject::tr("amivcs-gui not found at %1 -- looking for it again")
                       .arg(amivcsGui);
    }

    // Paths derived from the old root are stale for the same reason, and a
    // stale shared directory is worse than a missing one: Run would silently
    // copy the binary somewhere the emulator does not mount.
    const QString shared = s.value(QStringLiteral("run/sharedDir")).toString();
    if (!shared.isEmpty() && !QDir(shared).exists()
        && (storedRoot.isEmpty() || shared.startsWith(storedRoot))) {
        s.remove(QStringLiteral("run/sharedDir"));
        changes << QObject::tr("Shared directory reset to %1/shared").arg(root);
    }

    // Also catches the retired per-OS layout, fs-uae/{mac,lin,win}/, which
    // is now a single generated fs-uae/development.fs-uae.
    const QString config = s.value(QStringLiteral("run/fsUaeConfig")).toString();
    if (!config.isEmpty() && !QFileInfo::exists(config)) {
        s.remove(QStringLiteral("run/fsUaeConfig"));
        changes << QObject::tr("FS-UAE configuration reset: %1 no longer exists")
                       .arg(config);
    }

    const QString emulator = s.value(QStringLiteral("run/fsUaeBinary")).toString();
    if (!emulator.isEmpty() && !QFileInfo::exists(emulator)) {
        s.remove(QStringLiteral("run/fsUaeBinary"));
        changes << QObject::tr("FS-UAE binary reset: %1 no longer exists").arg(emulator);
    }

    return changes;
}

AppSettings &AppSettings::instance()
{
    static AppSettings settings;
    return settings;
}

QString AppSettings::toolchainRoot() const
{
    QSettings s;
    return s.value(QStringLiteral("toolchain/root"), defaultToolchainRoot()).toString();
}

void AppSettings::setToolchainRoot(const QString &path)
{
    QSettings s;
    s.setValue(QStringLiteral("toolchain/root"), path);
}

QString AppSettings::aceRoot() const
{
    QSettings s;
    return s.value(QStringLiteral("toolchain/aceRoot")).toString();
}

void AppSettings::setAceRoot(const QString &path)
{
    QSettings s;
    if (path.isEmpty())
        s.remove(QStringLiteral("toolchain/aceRoot"));
    else
        s.setValue(QStringLiteral("toolchain/aceRoot"), path);
}

QString AppSettings::aceSdkDir() const
{
    const QString ace = aceRoot();
    return (ace.isEmpty() ? toolchainRoot() : ace) + QStringLiteral("/sdk/ACE");
}

QString AppSettings::evoRoot() const
{
    QSettings s;
    return s.value(QStringLiteral("toolchain/evoRoot")).toString();
}

void AppSettings::setEvoRoot(const QString &path)
{
    QSettings s;
    if (path.isEmpty())
        s.remove(QStringLiteral("toolchain/evoRoot"));
    else
        s.setValue(QStringLiteral("toolchain/evoRoot"), path);
}

QString AppSettings::evoDir() const
{
    const QString evo = evoRoot();
    return evo.isEmpty() ? toolchainRoot() + QStringLiteral("/sdk/EVO") : evo;
}

QString AppSettings::vamosProgram() const
{
    QSettings s;
    const QString stored = s.value(QStringLiteral("toolchain/vamos")).toString();
    if (!stored.isEmpty() && QFileInfo(stored).isExecutable())
        return stored;
    const QString name = QStringLiteral("vamos");
    const QString inToolchain = QStandardPaths::findExecutable(
        name, {QDir(toolchainRoot()).filePath(QStringLiteral("bin"))});
    if (!inToolchain.isEmpty())
        return inToolchain;
    const QString inPath = QStandardPaths::findExecutable(name);
    if (!inPath.isEmpty())
        return inPath;
    // An app started from the Finder or a desktop has no shell PATH.
    return QStandardPaths::findExecutable(name, {QDir::homePath() + QStringLiteral("/.local/bin"),
                                                 QStringLiteral("/opt/homebrew/bin"),
                                                 QStringLiteral("/usr/local/bin")});
}

void AppSettings::setVamosProgram(const QString &path)
{
    QSettings s;
    if (path.isEmpty())
        s.remove(QStringLiteral("toolchain/vamos"));
    else
        s.setValue(QStringLiteral("toolchain/vamos"), path);
}

QString AppSettings::makeProgram() const
{
    QSettings s;
    const QString plain = QStringLiteral("make");
    const QString stored = s.value(QStringLiteral("toolchain/make")).toString();
    // Older versions stored the bare "make" with every OK in the dialog.
    if (!stored.isEmpty() && stored != plain)
        return stored;
#ifdef Q_OS_WIN
    QStringList dirs{QDir(toolchainRoot()).filePath(QStringLiteral("bin"))};
    // <base>/<pattern>/<sub>, the newest compiler first
    const auto add = [&dirs](const QString &base, const QString &pattern, const QString &sub) {
        const QDir dir(base);
        QStringList hits = dir.entryList({pattern}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        while (!hits.isEmpty())
            dirs << dir.filePath(hits.takeLast() + sub);
    };
    add(QStringLiteral("C:/Qt/Tools"), QStringLiteral("mingw*_64"), QStringLiteral("/bin"));
    const QString local = qEnvironmentVariable("LOCALAPPDATA");
    if (!local.isEmpty())
        add(local + QStringLiteral("/Microsoft/WinGet/Packages"), QStringLiteral("BrechtSanders.WinLibs*"),
            QStringLiteral("/mingw64/bin"));
    const QStringList names{plain, QStringLiteral("mingw32-make")};
    for (const QString &name : names) {
        const QString hit = QStandardPaths::findExecutable(name);
        if (!hit.isEmpty())
            return hit;
    }
    for (const QString &name : names) {
        const QString hit = QStandardPaths::findExecutable(name, dirs);
        if (!hit.isEmpty())
            return hit;
    }
#endif
    return plain;
}

void AppSettings::setMakeProgram(const QString &path)
{
    QSettings s;
    s.remove(QStringLiteral("toolchain/make"));
    // Found automatically: do not pin it down, it may move
    if (!path.isEmpty() && path != makeProgram())
        s.setValue(QStringLiteral("toolchain/make"), path);
}

QString AppSettings::unixToolsDir()
{
#ifdef Q_OS_WIN
    const QString rm = QStringLiteral("rm");
    if (!QStandardPaths::findExecutable(rm).isEmpty())
        return QString();
    QStringList dirs;
    // <Git>/cmd/git.exe or <Git>/bin/git.exe
    const QString git = QStandardPaths::findExecutable(QStringLiteral("git"));
    if (!git.isEmpty())
        dirs << QDir::cleanPath(QFileInfo(git).path() + QStringLiteral("/../usr/bin"));
    for (const char *var : {"ProgramW6432", "ProgramFiles", "LOCALAPPDATA"}) {
        const QString base = qEnvironmentVariable(var);
        if (!base.isEmpty())
            dirs << base + (qstrcmp(var, "LOCALAPPDATA") == 0 ? QStringLiteral("/Programs/Git/usr/bin")
                                                              : QStringLiteral("/Git/usr/bin"));
    }
    const QString hit = QStandardPaths::findExecutable(rm, dirs);
    return hit.isEmpty() ? QString() : QFileInfo(hit).path();
#else
    return QString();
#endif
}

bool AppSettings::hasUnixTools()
{
    return !QStandardPaths::findExecutable(QStringLiteral("rm")).isEmpty() || !unixToolsDir().isEmpty();
}

QString AppSettings::amivcsProgram() const
{
    QSettings s;
    const QString stored = s.value(QStringLiteral("vcs/amivcs")).toString();
    if (!stored.isEmpty())
        return stored;
    const QString inToolchain = QDir(toolchainRoot()).filePath(QStringLiteral("bin/amivcs"));
    if (QFileInfo(inToolchain).isExecutable())
        return inToolchain;
    return QStandardPaths::findExecutable(QStringLiteral("amivcs"));
}

QString AppSettings::amivcsGuiProgram() const
{
    QSettings s;
    const QString stored = s.value(QStringLiteral("vcs/amivcsGui")).toString();
    if (!stored.isEmpty())
        return stored;
    const QString cli = amivcsProgram();
    if (!cli.isEmpty()) {
        const QString beside = QFileInfo(cli).dir().filePath(QStringLiteral("amivcs-gui"));
        if (QFileInfo(beside).isExecutable())
            return beside;
    }
    const QString inToolchain = QDir(toolchainRoot()).filePath(QStringLiteral("bin/amivcs-gui"));
    if (QFileInfo(inToolchain).isExecutable())
        return inToolchain;
    return QStandardPaths::findExecutable(QStringLiteral("amivcs-gui"));
}

void AppSettings::setAmivcsGuiProgram(const QString &path)
{
    QSettings s;
    if (path.isEmpty())
        s.remove(QStringLiteral("vcs/amivcsGui"));
    else
        s.setValue(QStringLiteral("vcs/amivcsGui"), path);
}

void AppSettings::setAmivcsProgram(const QString &path)
{
    QSettings s;
    if (path.isEmpty())
        s.remove(QStringLiteral("vcs/amivcs"));
    else
        s.setValue(QStringLiteral("vcs/amivcs"), path);
}

QString AppSettings::fsUaeBinary() const
{
    QSettings s;
    const QString stored = s.value(QStringLiteral("run/fsUaeBinary")).toString();
    if (!stored.isEmpty())
        return stored;
    // Probe rather than default to the macOS bundle path, which was simply
    // wrong on the other two platforms. Falls back to the bare name so PATH
    // still gets a chance if nothing is found.
    const QString found = EmulatorRunner::findEmulatorBinary();
    if (!found.isEmpty())
        return found;
    return QStringLiteral("fs-uae");
}

void AppSettings::setFsUaeBinary(const QString &path)
{
    QSettings s;
    s.setValue(QStringLiteral("run/fsUaeBinary"), path);
}

QString AppSettings::fsUaeConfig() const
{
    QSettings s;
    return s.value(QStringLiteral("run/fsUaeConfig")).toString();
}

void AppSettings::setFsUaeConfig(const QString &path)
{
    QSettings s;
    s.setValue(QStringLiteral("run/fsUaeConfig"), path);
}

QMap<QString, QString> AppSettings::sdkRootOverrides() const
{
    QSettings s;
    QMap<QString, QString> result;
    s.beginGroup(QStringLiteral("sdkRoots"));
    for (const QString &id : s.childKeys()) {
        const QString path = s.value(id).toString().trimmed();
        if (!path.isEmpty())
            result.insert(id, path);
    }
    s.endGroup();
    return result;
}

void AppSettings::setSdkRootOverride(const QString &id, const QString &path)
{
    QSettings s;
    const QString key = QStringLiteral("sdkRoots/") + id;
    if (path.trimmed().isEmpty())
        s.remove(key);
    else
        s.setValue(key, path.trimmed());
}

QString AppSettings::sharedDir() const
{
    QSettings s;
    return s.value(QStringLiteral("run/sharedDir"),
                    toolchainRoot() + QStringLiteral("/shared"))
        .toString();
}

void AppSettings::setSharedDir(const QString &path)
{
    QSettings s;
    s.setValue(QStringLiteral("run/sharedDir"), path);
}

QString AppSettings::editorFontFamily() const
{
    QSettings s;
    return s.value(QStringLiteral("editor/fontFamily")).toString();
}

void AppSettings::setEditorFontFamily(const QString &family)
{
    QSettings s;
    s.setValue(QStringLiteral("editor/fontFamily"), family);
}

int AppSettings::editorFontPointSize() const
{
    QSettings s;
    return s.value(QStringLiteral("editor/fontPointSize"), 12).toInt();
}

void AppSettings::setEditorFontPointSize(int size)
{
    QSettings s;
    s.setValue(QStringLiteral("editor/fontPointSize"), size);
}

int AppSettings::editorTabWidth() const
{
    QSettings s;
    return s.value(QStringLiteral("editor/tabWidth"), 4).toInt();
}

void AppSettings::setEditorTabWidth(int chars)
{
    QSettings s;
    s.setValue(QStringLiteral("editor/tabWidth"), chars);
}

QString AppSettings::theme() const
{
    QSettings s;
    return s.value(QStringLiteral("editor/theme"), QStringLiteral("system")).toString();
}

void AppSettings::setTheme(const QString &theme)
{
    QSettings s;
    s.setValue(QStringLiteral("editor/theme"), theme);
}

QStringList AppSettings::recentProjects() const
{
    QSettings s;
    return s.value(QStringLiteral("recentProjects")).toStringList();
}

void AppSettings::addRecentProject(const QString &path)
{
    QSettings s;
    QStringList list = recentProjects();
    list.removeAll(path);
    list.prepend(path);
    while (list.size() > kMaxRecentProjects)
        list.removeLast();
    s.setValue(QStringLiteral("recentProjects"), list);
}
