#ifndef AIDE_TOOLCHAIN_H
#define AIDE_TOOLCHAIN_H

/* Portable C99 mirror of build/ToolchainConfig.h -- resolves the fixed,
 * per-OS toolchain paths under a toolchain root (verified ground truth:
 * bin/{vc,vasmm68k_mot,vlink}, targets/m68k-amigaos). */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AideToolchainConfig {
    char *root;
    char *aceRoot; /* NULL = ACE BASIC in its default place, see below */
    char *evoRoot; /* NULL = E-VO in its default place, see below */
    char *vamosProgram; /* host only; NULL = "vamos" from the path */
} AideToolchainConfig;

void aide_toolchain_init(AideToolchainConfig *tc, const char *root);
void aide_toolchain_free(AideToolchainConfig *tc);

/* ACE BASIC somewhere else than its default place. The default is `root`
 * itself on the host and the ACE:/ACElib: assigns on the Amiga; NULL, ""
 * or "ACE:" selects it. The layout below ace_root differs as ACE itself
 * does: host bin/{ace,yap} + sdk/ACE (as its "install" target makes it),
 * Amiga bin/{ace,yap} + lib (the drawer from Aminet). A trailing '/' is
 * dropped -- to AmigaDOS "Work:ACE/" + "/bin" would be the parent. */
void aide_toolchain_set_ace_root(AideToolchainConfig *tc, const char *ace_root);

/* E-VO (the only Amiga E compiler supported) in its own drawer, as its
 * archive unpacks: Bin/EVO, Modules/. The default is `root`/sdk/EVO on the
 * host and the command "evo" from the path on the Amiga; NULL or "" selects
 * it. A trailing '/' is dropped. */
void aide_toolchain_set_evo_root(AideToolchainConfig *tc, const char *evo_root);

/* E-VO is an Amiga program; on the host vamos (from amitools) runs it.
 * NULL or "" = "vamos" from the path. */
void aide_toolchain_set_vamos_program(AideToolchainConfig *tc, const char *program);

/* ".exe" when built for Windows, "" otherwise -- decided at compile time
 * via #ifdef _WIN32/__CYGWIN__, matching Q_OS_WIN's scope exactly. */
const char *aide_toolchain_exe_suffix(void);

/* All of the following return a freshly malloc'd path; caller frees(). */
char *aide_toolchain_vc_path(const AideToolchainConfig *tc);
char *aide_toolchain_vbccm68k_path(const AideToolchainConfig *tc);
char *aide_toolchain_vasm_path(const AideToolchainConfig *tc);
char *aide_toolchain_vlink_path(const AideToolchainConfig *tc);
char *aide_toolchain_include_dir(const AideToolchainConfig *tc);
char *aide_toolchain_lib_dir(const AideToolchainConfig *tc);

/* ACE BASIC on the host, below aceRoot if set, else next to vbcc under
 * the same root, as installed by the ACE repo's
 * "make -f Makefile-host install": bin/{ace,yap} plus an sdk/ACE tree. */
char *aide_toolchain_ace_path(const AideToolchainConfig *tc);
char *aide_toolchain_yap_path(const AideToolchainConfig *tc);
char *aide_toolchain_ace_sdk_dir(const AideToolchainConfig *tc);
char *aide_toolchain_ace_lib_dir(const AideToolchainConfig *tc);
char *aide_toolchain_ace_include_dir(const AideToolchainConfig *tc);
char *aide_toolchain_ace_bmaps_dir(const AideToolchainConfig *tc);

/* The host's E-VO drawer: evoRoot if set, else `root`/sdk/EVO. */
char *aide_toolchain_evo_dir(const AideToolchainConfig *tc);

#ifdef __cplusplus
}
#endif

#endif /* AIDE_TOOLCHAIN_H */
