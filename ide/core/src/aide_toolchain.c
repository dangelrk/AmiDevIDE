#include "aide/aide_toolchain.h"
#include "aide/aide_str.h"

#include <stdlib.h>
#include <string.h>

void aide_toolchain_init(AideToolchainConfig *tc, const char *root)
{
    tc->root = aide_strdup(root ? root : "");
    tc->aceRoot = NULL;
    tc->evoRoot = NULL;
    tc->vamosProgram = NULL;
}

/* A root as the user typed it, without trailing slashes */
static char *root_dup(const char *root)
{
    char *s = aide_strdup(root);
    size_t len = strlen(s);
    while (len > 1 && s[len - 1] == '/')
        s[--len] = '\0';
    return s;
}

void aide_toolchain_set_evo_root(AideToolchainConfig *tc, const char *evo_root)
{
    free(tc->evoRoot);
    tc->evoRoot = (evo_root && evo_root[0]) ? root_dup(evo_root) : NULL;
}

void aide_toolchain_set_vamos_program(AideToolchainConfig *tc, const char *program)
{
    free(tc->vamosProgram);
    tc->vamosProgram = (program && program[0]) ? aide_strdup(program) : NULL;
}

void aide_toolchain_set_ace_root(AideToolchainConfig *tc, const char *ace_root)
{
    free(tc->aceRoot);
    tc->aceRoot = NULL;
    if (!ace_root || !ace_root[0] || aide_str_ieq(ace_root, "ACE:"))
        return;
    tc->aceRoot = root_dup(ace_root);
}

static const char *ace_base(const AideToolchainConfig *tc)
{
    return tc->aceRoot ? tc->aceRoot : tc->root;
}

void aide_toolchain_free(AideToolchainConfig *tc)
{
    free(tc->root);
    free(tc->aceRoot);
    free(tc->evoRoot);
    free(tc->vamosProgram);
    tc->root = NULL;
    tc->aceRoot = NULL;
    tc->evoRoot = NULL;
    tc->vamosProgram = NULL;
}

const char *aide_toolchain_exe_suffix(void)
{
#if defined(_WIN32) || defined(__CYGWIN__)
    return ".exe";
#else
    return "";
#endif
}

static char *joined(const char *root, const char *suffix)
{
    AideStr s;
    aide_str_init(&s);
    aide_str_append(&s, root);
    aide_str_append_path(&s, suffix);
    return aide_str_take(&s);
}

static char *tool_path(const char *root, const char *rel)
{
    AideStr s;
    aide_str_init(&s);
    aide_str_append(&s, root);
    aide_str_append_path(&s, rel);
    aide_str_append(&s, aide_toolchain_exe_suffix());
    return aide_str_take(&s);
}

char *aide_toolchain_vc_path(const AideToolchainConfig *tc)
{
    AideStr s;
    aide_str_init(&s);
    aide_str_append(&s, tc->root);
    aide_str_append_path(&s, "/bin/vc");
    aide_str_append(&s, aide_toolchain_exe_suffix());
    return aide_str_take(&s);
}

char *aide_toolchain_vbccm68k_path(const AideToolchainConfig *tc)
{
    AideStr s;
    aide_str_init(&s);
    aide_str_append(&s, tc->root);
    aide_str_append_path(&s, "/bin/vbccm68k");
    aide_str_append(&s, aide_toolchain_exe_suffix());
    return aide_str_take(&s);
}

char *aide_toolchain_vasm_path(const AideToolchainConfig *tc)
{
    AideStr s;
    aide_str_init(&s);
    aide_str_append(&s, tc->root);
    aide_str_append_path(&s, "/bin/vasmm68k_mot");
    aide_str_append(&s, aide_toolchain_exe_suffix());
    return aide_str_take(&s);
}

char *aide_toolchain_vlink_path(const AideToolchainConfig *tc)
{
    AideStr s;
    aide_str_init(&s);
    aide_str_append(&s, tc->root);
    aide_str_append_path(&s, "/bin/vlink");
    aide_str_append(&s, aide_toolchain_exe_suffix());
    return aide_str_take(&s);
}

char *aide_toolchain_include_dir(const AideToolchainConfig *tc)
{
    return joined(tc->root, "/targets/m68k-amigaos/include");
}

char *aide_toolchain_lib_dir(const AideToolchainConfig *tc)
{
    return joined(tc->root, "/targets/m68k-amigaos/lib");
}

/* ACE BASIC toolchain, installed alongside vbcc by the ACE repo's
 * src/make/Makefile-host install target: bin/{ace,yap} and an sdk/ACE
 * holding the runtime libraries, .bmap library offset maps, BASIC headers,
 * prototype icon and reusable submodules. */

char *aide_toolchain_ace_path(const AideToolchainConfig *tc)
{
    return tool_path(ace_base(tc), "/bin/ace");
}

char *aide_toolchain_yap_path(const AideToolchainConfig *tc)
{
    return tool_path(ace_base(tc), "/bin/yap");
}

char *aide_toolchain_ace_sdk_dir(const AideToolchainConfig *tc)
{
    return joined(ace_base(tc), "/sdk/ACE");
}

char *aide_toolchain_ace_lib_dir(const AideToolchainConfig *tc)
{
    return joined(ace_base(tc), "/sdk/ACE/lib");
}

char *aide_toolchain_ace_include_dir(const AideToolchainConfig *tc)
{
    return joined(ace_base(tc), "/sdk/ACE/include");
}

char *aide_toolchain_ace_bmaps_dir(const AideToolchainConfig *tc)
{
    return joined(ace_base(tc), "/sdk/ACE/bmaps");
}

char *aide_toolchain_evo_dir(const AideToolchainConfig *tc)
{
    return tc->evoRoot ? aide_strdup(tc->evoRoot) : joined(tc->root, "/sdk/EVO");
}
