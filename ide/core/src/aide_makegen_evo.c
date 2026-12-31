/* The Makefile of an E-VO project (Amiga E). A generator of its own beside
 * aide_makegen.c: E-VO is compiler, assembler and linker in one, so nothing
 * of the object/link scheme there applies. What it does to a source, as
 * verified with 3.8.1 on an Amiga and 3.10.0 under vamos:
 *
 *  - The output has no option for its place: a program appears as "main"
 *    next to main.e, a source with OPT MODULE as "calc.m" next to calc.e.
 *    The program is moved to TARGET, a module stays -- E wants it there.
 *  - MODULE '*util/calc' is looked up from the current directory, not from
 *    the source's, so E-VO runs in the directory of the source.
 *  - The module cache is resident and keyed by the name as written: it
 *    hands out stale modules, even those of another project. IGNORECACHE.
 *  - An error returns 5, which the Amiga's make does not stop at, or even
 *    0. So the old output is deleted first, and the new one has to exist.
 *
 * All paths are relative to the project root, make's current directory, in
 * both dialects. */

#include "aide/aide_makegen.h"
#include "aide/aide_evoparser.h"
#include "aide/aide_fs.h"
#include "aide/aide_str.h"

#include <stdlib.h>
#include <string.h>

typedef struct EvoUnit {
    const char *path; /* src/util/calc.e */
    char *base;       /* src/util/calc */
    int read;         /* the file could be read: isModule/imports are true */
    int isModule;
    AideStrList imports; /* own modules, as base paths */
    int state;           /* 0 = not visited, 1 = on the path, 2 = done */
} EvoUnit;

typedef struct EvoBuild {
    EvoUnit *units;
    size_t count;
    int main;        /* index of the program, -1 = none */
    size_t *order;   /* modules in build order */
    size_t ordered;
    AideStr cycle;   /* "a.e -> b.e -> a.e" */
} EvoBuild;

/* MODULE '*name' in a source of directory `dir`, as the path of the module
 * from the project root without ".m". Amiga rules: a '/' without a name
 * before it goes up one directory. NULL if it leaves the project. */
static char *resolve_import(const char *sourcePath, const char *name)
{
    const char *slash = strrchr(sourcePath, '/');
    AideStr s;

    aide_str_init(&s);
    if (slash)
        aide_str_append_n(&s, sourcePath, (size_t)(slash - sourcePath));
    while (*name) {
        const char *end = strchr(name, '/');
        const size_t len = end ? (size_t)(end - name) : strlen(name);
        if (memchr(name, ':', len)) {
            aide_str_free(&s);
            return NULL;
        }
        if (len == 0) {
            char *up;
            if (s.len == 0) {
                aide_str_free(&s);
                return NULL;
            }
            up = strrchr(s.data, '/');
            s.len = up ? (size_t)(up - s.data) : 0;
            s.data[s.len] = '\0';
        } else {
            if (s.len > 0)
                aide_str_append_char(&s, '/');
            aide_str_append_n(&s, name, len);
        }
        name += len + (end ? 1 : 0);
    }
    return aide_str_take(&s);
}

static void load_units(EvoBuild *b, const AideProject *project, const char *project_root)
{
    size_t i, k;

    b->units = (EvoUnit *)calloc(project->sources.count + 1, sizeof(EvoUnit));
    b->order = (size_t *)calloc(project->sources.count + 1, sizeof(size_t));
    b->count = b->ordered = 0;
    b->main = -1;
    aide_str_init(&b->cycle);

    for (i = 0; i < project->sources.count; ++i) {
        const char *path = project->sources.items[i];
        EvoUnit *u;
        AideStr abs;
        char *text;
        size_t size;

        if (!aide_evo_is_source(path))
            continue;
        u = &b->units[b->count++];
        u->path = path;
        u->base = aide_strndup(path, strlen(path) - 2);
        aide_strlist_init(&u->imports);

        aide_str_init(&abs);
        aide_str_append(&abs, project_root);
        if (abs.len > 0) {
            aide_str_append_char(&abs, '/');
            /* "Work:" takes no slash */
            if (abs.len > 1 && (abs.data[abs.len - 2] == ':' || abs.data[abs.len - 2] == '/'))
                abs.data[--abs.len] = '\0';
        }
        aide_str_append(&abs, path);
        if (aide_fs_read_file(abs.data, &text, &size)) {
            AideEvoParseResult r;
            aide_evoparser_result_init(&r);
            aide_evoparser_parse(text, path, &r);
            u->read = 1;
            u->isModule = r.isModule;
            for (k = 0; k < r.modules.count; ++k) {
                if (r.modules.items[k][0] == '*') {
                    char *base = resolve_import(path, r.modules.items[k] + 1);
                    if (base)
                        aide_strlist_push_owned(&u->imports, base);
                }
            }
            aide_evoparser_result_free(&r);
            free(text);
        }
        aide_str_free(&abs);
    }
}

static void free_units(EvoBuild *b)
{
    size_t i;
    for (i = 0; i < b->count; ++i) {
        free(b->units[i].base);
        aide_strlist_free(&b->units[i].imports);
    }
    free(b->units);
    free(b->order);
    aide_str_free(&b->cycle);
}

/* The program: the source named like the binary, else the first one that
 * is not a module. */
static void find_main(EvoBuild *b, const AideProject *project)
{
    size_t i;
    for (i = 0; i < b->count; ++i) {
        const char *slash = strrchr(b->units[i].base, '/');
        if (b->units[i].isModule)
            continue;
        if (aide_str_ieq(slash ? slash + 1 : b->units[i].base, project->output.binary)) {
            b->main = (int)i;
            return;
        }
        if (b->main < 0)
            b->main = (int)i;
    }
}

/* Is it built as a module? A source that could not be read is taken for
 * one unless it is the program; the build reports it. */
static int is_module(const EvoBuild *b, size_t i)
{
    return (int)i != b->main && (b->units[i].isModule || !b->units[i].read);
}

static int find_unit(const EvoBuild *b, const char *base)
{
    size_t i;
    for (i = 0; i < b->count; ++i)
        if (aide_str_ieq(b->units[i].base, base)) /* names on the Amiga ignore case */
            return (int)i;
    return -1;
}

/* Depth first: what a unit imports comes before it. Returns 0 on a cycle,
 * which is then spelled out in b->cycle. */
static int visit(EvoBuild *b, size_t i)
{
    EvoUnit *u = &b->units[i];
    size_t k;

    if (u->state == 2)
        return 1;
    u->state = 1;
    for (k = 0; k < u->imports.count; ++k) {
        const int dep = find_unit(b, u->imports.items[k]);
        if (dep < 0 || !is_module(b, (size_t)dep))
            continue;
        if (b->units[dep].state == 1) {
            aide_str_append(&b->cycle, b->units[dep].path);
            aide_str_append(&b->cycle, " <- ");
            aide_str_append(&b->cycle, u->path);
            return 0;
        }
        if (!visit(b, (size_t)dep)) {
            /* go on until the chain is closed */
            const char *first = b->cycle.data;
            const size_t n = strlen(b->units[i].path);
            const size_t len = b->cycle.len;
            const size_t fn = strcspn(first, " ");
            const int closed = len > fn + 4 && len > fn
                && strncmp(b->cycle.data + len - fn, first, fn) == 0
                && strncmp(b->cycle.data + len - fn - 4, " <- ", 4) == 0;
            if (!closed && n > 0) {
                aide_str_append(&b->cycle, " <- ");
                aide_str_append(&b->cycle, u->path);
            }
            return 0;
        }
    }
    u->state = 2;
    if (is_module(b, i))
        b->order[b->ordered++] = i;
    return 1;
}

static void append_note(AideStr *s, const char *file, const char *severity, const char *text)
{
    aide_str_append(s, "$(info [E-VO] ");
    aide_str_append(s, file);
    aide_str_append(s, severity);
    aide_str_append(s, text);
    aide_str_append_char(s, ')');
}

/* " a.m b.m": the modules a unit waits for */
static void append_imports(AideStr *s, const EvoBuild *b, const EvoUnit *u)
{
    size_t k;
    for (k = 0; k < u->imports.count; ++k) {
        const int dep = find_unit(b, u->imports.items[k]);
        if (dep < 0 || !is_module(b, (size_t)dep))
            continue;
        aide_str_append_char(s, ' ');
        aide_str_append(s, b->units[dep].base);
        aide_str_append(s, ".m");
    }
}

/* The call itself, in the source's directory */
static void append_compile(AideStr *s, const EvoUnit *u, int amiga)
{
    const char *slash = strrchr(u->base, '/');
    const char *name = slash ? slash + 1 : u->base;
    const size_t dirLen = slash ? (size_t)(slash - u->base) : 0;

    aide_str_append_char(s, '\t');
    if (amiga) {
        if (dirLen > 0) {
            aide_str_append(s, "cd \"");
            aide_str_append_n(s, u->base, dirLen);
            aide_str_append(s, "\" && ");
        }
        aide_str_append(s, "$(EVO) \"");
    } else {
        aide_str_append(s, "$(EVO) --cwd \"proj:");
        aide_str_append_n(s, u->base, dirLen);
        aide_str_append(s, "\" -- evo:Bin/EVO \"");
    }
    aide_str_append(s, name);
    aide_str_append(s, "\" $(EVOFLAGS)\n");
}

static void append_progress(AideStr *s, size_t n, size_t total, const char *path, int amiga)
{
    aide_str_append(s, amiga ? "\t@Echo \"" : "\t@echo \"");
    aide_str_appendf(s, "[%d/%d] ", (int)n, (int)total);
    aide_str_append(s, path);
    aide_str_append(s, "\"\n");
}

static void append_delete(AideStr *s, const char *path, const char *suffix, int amiga)
{
    aide_str_append(s, amiga ? "\t@-Delete >NIL: \"" : "\t@rm -f \"");
    aide_str_append(s, path);
    aide_str_append(s, suffix);
    aide_str_append(s, amiga ? "\" QUIET\n" : "\"\n");
}

/* Phony rules: what of the project is not built and why, then everything */
static void append_all_rule(AideStr *s, const EvoBuild *b, const AideProject *project, int amiga)
{
    size_t i;

    aide_str_append(s, "notes");
    aide_str_append(s, amiga ? " :\n" : ":\n");
    for (i = 0; i < project->sources.count; ++i) {
        if (aide_evo_is_source(project->sources.items[i]))
            continue;
        aide_str_append(s, "\t@");
        append_note(s, project->sources.items[i], ": warning: ",
                    "not built, E-VO only compiles .e sources");
        aide_str_append_char(s, '\n');
    }
    for (i = 0; i < b->count; ++i) {
        if ((int)i == b->main || is_module(b, i))
            continue;
        aide_str_append(s, "\t@");
        append_note(s, b->units[i].path, ": warning: ",
                    "not built, it has no OPT MODULE and is not the program");
        aide_str_append_char(s, '\n');
    }
    aide_str_append_char(s, '\n');

    aide_str_append(s, amiga ? "all : " : "all: ");
    aide_str_append(s, "notes $(MODULES) $(TARGET)\n");
    if (amiga)
        /* see aide_makegen.c: the build launcher looks for this */
        aide_str_append(s, "\t@Echo \"--AIDE-BUILD-OK--\"\n");
    aide_str_append_char(s, '\n');
}

char *aide_makegen_evo_generate(const AideToolchainConfig *toolchain, const AideProject *project,
                                const char *project_root, AideMakeDialect dialect)
{
    const int amiga = (dialect == AIDE_MAKE_DIALECT_AMIGADOS);
    const char *assign = amiga ? " = " : " := ";
    const char *colon = amiga ? " : " : ": ";
    EvoBuild b;
    AideStr s, target;
    size_t i, total;
    int ok = 1;

    load_units(&b, project, project_root);
    find_main(&b, project);
    for (i = 0; i < b.count && ok; ++i)
        ok = visit(&b, i);
    total = b.ordered + 1;

    aide_str_init(&target);
    aide_str_append(&target, project->output.targetDir);
    if (target.len > 0 && target.data[target.len - 1] != ':')
        aide_str_append_char(&target, '/');
    aide_str_append(&target, project->output.binary);

    aide_str_init(&s);
    aide_str_append(&s, "# Generated by AmigaIDE -- DO NOT EDIT (regenerated on every build)\n");
    aide_str_append(&s, "# Amiga E, compiled by E-VO\n");
    if (amiga) {
        /* the command from the path, or the drawer of the user's own */
        aide_str_append(&s, "EVO = ");
        if (toolchain->evoRoot) {
            aide_str_append_char(&s, '"');
            aide_str_append(&s, toolchain->evoRoot);
            aide_str_append_path(&s, "/Bin/EVO");
            aide_str_append_char(&s, '"');
        } else {
            aide_str_append(&s, "evo");
        }
        aide_str_append_char(&s, '\n');
    } else {
        aide_str_append(&s, "VBCC ?= ");
        aide_str_append(&s, toolchain->root);
        aide_str_append(&s, "\nEVO_ROOT := ");
        aide_str_append(&s, toolchain->evoRoot ? toolchain->evoRoot : "$(VBCC)/sdk/EVO");
        aide_str_append(&s, "\nVAMOS := ");
        aide_str_append(&s, toolchain->vamosProgram ? toolchain->vamosProgram : "vamos");
        aide_str_append(&s, "\n# E-VO is an Amiga program; vamos runs it here\n"
                            "EVO := \"$(VAMOS)\" -q -S -C 68020 -m 20000 -H disable"
                            " -V \"proj:$(CURDIR)\" -V \"evo:$(EVO_ROOT)\""
                            " -a emodules:evo:Modules\n");
    }

    aide_str_append(&s, "EVOFLAGS");
    aide_str_append(&s, assign);
    aide_str_append(&s, "IGNORECACHE");
    if (project->compiler.optLevel > 0)
        aide_str_append(&s, " OPTI");
    if (project->compiler.debugSymbols)
        aide_str_append(&s, " DEBUG");
    for (i = 0; i < project->compiler.extraCFlags.count; ++i) {
        aide_str_append_char(&s, ' ');
        aide_str_append(&s, project->compiler.extraCFlags.items[i]);
    }
    /* last: DEFINE takes every word that follows */
    for (i = 0; i < project->defines.count; ++i) {
        aide_str_append(&s, i == 0 ? " DEFINE " : " ");
        aide_str_append(&s, project->defines.items[i]);
    }
    aide_str_append(&s, "\n\n");

    aide_str_append(&s, "BINDIR");
    aide_str_append(&s, assign);
    aide_str_append(&s, project->output.targetDir);
    aide_str_append(&s, "\nTARGET");
    aide_str_append(&s, assign);
    aide_str_append(&s, target.data);
    aide_str_append(&s, "\nMODULES");
    aide_str_append(&s, assign);
    for (i = 0; i < b.ordered; ++i) {
        if (i > 0)
            aide_str_append_char(&s, ' ');
        aide_str_append(&s, b.units[b.order[i]].base);
        aide_str_append(&s, ".m");
    }
    aide_str_append(&s, "\n\n");

    if (!ok || b.main < 0) {
        const char *file = b.count > 0 ? b.units[0].path : project->name;
        aide_str_append(&s, amiga ? "all :\n\t@" : "all:\n\t@");
        if (!ok) {
            AideStr text;
            char *at = strstr(b.cycle.data, " <- ");
            char *first = aide_strndup(b.cycle.data, at ? (size_t)(at - b.cycle.data) : b.cycle.len);
            aide_str_init(&text);
            aide_str_append(&text, "the modules import each other, no order can build them: ");
            aide_str_append(&text, b.cycle.data);
            append_note(&s, first, ": error: ", text.data);
            aide_str_free(&text);
            free(first);
        } else {
            append_note(&s, file, ": error: ",
                        b.count > 0 ? "no program, every source has OPT MODULE"
                                    : "the project has no .e source");
        }
        aide_str_append(&s, "$(error E-VO)\n\n");
    } else {
        const EvoUnit *prog = &b.units[b.main];
        const int inPlace = aide_str_ieq(prog->base, target.data);

        append_all_rule(&s, &b, project, amiga);

        for (i = 0; i < b.ordered; ++i) {
            const EvoUnit *u = &b.units[b.order[i]];
            aide_str_append(&s, u->base);
            aide_str_append(&s, ".m");
            aide_str_append(&s, colon);
            aide_str_append(&s, u->path);
            append_imports(&s, &b, u);
            aide_str_append_char(&s, '\n');
            append_delete(&s, u->base, ".m", amiga);
            append_progress(&s, i + 1, total, u->path, amiga);
            append_compile(&s, u, amiga);
            aide_str_append(&s, amiga ? "\t@Type >NIL: \"" : "\t@test -f \"");
            aide_str_append(&s, u->base);
            aide_str_append(&s, ".m\"\n\n");
        }

        aide_str_append(&s, "$(TARGET)");
        aide_str_append(&s, colon);
        aide_str_append(&s, prog->path);
        append_imports(&s, &b, prog);
        aide_str_append(&s, amiga ? "\n\t@-Makedir >NIL: \"$(BINDIR)\"\n" : "\n\t@mkdir -p \"$(BINDIR)\"\n");
        append_delete(&s, "$(TARGET)", "", amiga);
        if (!inPlace)
            append_delete(&s, prog->base, "", amiga);
        append_progress(&s, total, total, prog->path, amiga);
        append_compile(&s, prog, amiga);
        if (inPlace) {
            aide_str_append(&s, amiga ? "\t@Type >NIL: \"$(TARGET)\"\n" : "\t@test -f \"$(TARGET)\"\n");
        } else if (amiga) {
            aide_str_append(&s, "\t@Copy \"");
            aide_str_append(&s, prog->base);
            aide_str_append(&s, "\" TO \"$(TARGET)\" QUIET\n");
            append_delete(&s, prog->base, "", amiga);
        } else {
            aide_str_append(&s, "\t@mv \"");
            aide_str_append(&s, prog->base);
            aide_str_append(&s, "\" \"$(TARGET)\"\n");
        }
        aide_str_append_char(&s, '\n');
    }

    /* Only what the build made: a .m without its source stays. */
    aide_str_append(&s, amiga ? "clean :\n" : "clean:\n");
    append_delete(&s, "$(TARGET)", "", amiga);
    for (i = 0; i < b.count; ++i)
        if (is_module(&b, i) && b.units[i].read) /* without its source it could not come back */
            append_delete(&s, b.units[i].base, ".m", amiga);
    aide_str_append(&s, amiga ? "\n.PHONY : all notes clean\n" : "\n.PHONY: all notes clean\n");

    aide_str_free(&target);
    free_units(&b);
    return aide_str_take(&s);
}
