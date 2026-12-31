#pragma once

#include <QMap>
#include <QString>
#include <QStringList>

// Thin QSettings wrapper for global (cross-project) IDE settings.
// M1: editor look & feel + toolchain root. M2 extends with FS-UAE paths,
// shared dir, recent projects, user-defined SDKs.
class AppSettings {
public:
    static AppSettings &instance();

    QString toolchainRoot() const;
    void setToolchainRoot(const QString &path);

    /* The toolchain tree this copy of the IDE lives in, worked out from the
     * executable's own location -- amigaide is deployed into <toolchain>/bin,
     * so the tree can be moved, renamed or copied to another machine and
     * still be found. Empty when the IDE is running from a build tree, where
     * the compile-time default applies instead. */
    static QString detectToolchainRoot();

    /* True if `dir` contains a usable toolchain (bin/vc). */
    static bool looksLikeToolchain(const QString &dir);

    /* Repairs settings left over from an earlier installation: a toolchain
     * root that no longer exists, and the paths derived from it. Returns one
     * human-readable line per change, empty when there was nothing to do.
     *
     * Needed because QSettings outlives the tree it describes. Moving the
     * toolchain -- or migrating from the old ~/Dev/amiga layout -- leaves a
     * stored path pointing at nothing, and the first sign of it is `make`
     * reporting "No such file or directory" for vc. */
    QStringList migrateStaleSettings();

    /* ACE BASIC outside the toolchain: the directory with bin/ace and
     * sdk/ACE, as ACE's "make install" lays it out. Optional -- "" means
     * it lives in the toolchain root. Stored under "toolchain/aceRoot". */
    QString aceRoot() const;
    void setAceRoot(const QString &path);
    /* sdk/ACE below aceRoot() or, by default, the toolchain root. */
    QString aceSdkDir() const;
    /* True if `dir` contains bin/ace and sdk/ACE. */
    static bool looksLikeAce(const QString &dir);

    /* E-VO, the one Amiga E compiler this IDE supports: the directory with
     * Bin/EVO and Modules, as its archive unpacks. Optional -- "" means
     * sdk/EVO in the toolchain root. Stored under "toolchain/evoRoot". */
    QString evoRoot() const;
    void setEvoRoot(const QString &path);
    /* evoRoot() or the default place. */
    QString evoDir() const;
    /* True if `dir` contains Bin/EVO and Modules. */
    static bool looksLikeEvo(const QString &dir);
    /* vamos (amitools) runs E-VO, an Amiga program, on this computer.
     * Stored under "toolchain/vamos". Default: <toolchain>/bin/vamos, else
     * vamos from PATH or where pipx, uv and Homebrew put it, else "". */
    QString vamosProgram() const;
    void setVamosProgram(const QString &path);

    /* GNU make, stored under "toolchain/make". Default: "make". On Windows,
     * where MinGW calls it mingw32-make, the first one found in PATH,
     * <toolchain>/bin, Qt's MinGW or WinLibs (winget); "make" if none is. */
    QString makeProgram() const;
    /* Empty, or what is found anyway: back to the default. */
    void setMakeProgram(const QString &path);
    /* The Makefiles call rm, mv, mkdir and test. Returns the directory of
     * Git for Windows that has them when PATH does not; "" if PATH does,
     * if there is no Git, and always on other systems. */
    static QString unixToolsDir();
    /* True if rm is in PATH or in unixToolsDir(). */
    static bool hasUnixTools();

    /* AmiVCS (optional tool, like vc or ace): the amivcs program. Stored
     * as an absolute path -- a Finder-launched app has no shell PATH.
     * Default: <toolchain>/bin/amivcs, else amivcs from PATH, else "". */
    QString amivcsProgram() const;
    void setAmivcsProgram(const QString &path);
    /* The stand-alone AmiVCS GUI (amivcs-gui), started by Project >
     * Open AmiVCS GUI. Stored under "vcs/amivcsGui". Default: amivcs-gui
     * next to amivcs, then <toolchain>/bin, then PATH, else "". */
    QString amivcsGuiProgram() const;
    void setAmivcsGuiProgram(const QString &path);

    /* Where a built-in SDK lives, if not in its default place under
     * <toolchain>/sdk ("NDK_3.2", ...): SDK id -> base directory, stored
     * under "sdkRoots/<id>". Optional -- no entry means the default.
     * Applied through aide_sdk_list_set_root() by SdkRegistry::reload(). */
    QMap<QString, QString> sdkRootOverrides() const;
    /* An empty path removes the entry, i.e. back to the default. */
    void setSdkRootOverride(const QString &id, const QString &path);

    QString fsUaeBinary() const;
    void setFsUaeBinary(const QString &path);

    QString fsUaeConfig() const;
    void setFsUaeConfig(const QString &path);

    QString sharedDir() const;
    void setSharedDir(const QString &path);

    QString editorFontFamily() const;
    void setEditorFontFamily(const QString &family);

    int editorFontPointSize() const;
    void setEditorFontPointSize(int size);

    int editorTabWidth() const;
    void setEditorTabWidth(int chars);

    // "system", or one of EditorTheme::allThemes()'s ids (e.g. "one-dark").
    QString theme() const;
    void setTheme(const QString &theme);

    QStringList recentProjects() const;
    void addRecentProject(const QString &path);

private:
    AppSettings() = default;
};
