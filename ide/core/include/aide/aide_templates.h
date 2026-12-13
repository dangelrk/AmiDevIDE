#ifndef AIDE_TEMPLATES_H
#define AIDE_TEMPLATES_H

/* Project templates (since 0.8): "New Project from Template..." in both
 * frontends, and the starter file of a minimal project.
 *
 * The templates live as plain files under ide/templates/<id>/, described
 * by a template.json each; ide/core/tools/gen_templates.py embeds them
 * into src/aide_templates_data.c (checked in -- the native Amiga build
 * has no Python; ctest checks it is current). Embedded, they travel with
 * either binary and need no install path.
 *
 * In a template file, @NAME@ becomes the project name, @BINARY@ the
 * output binary (or the name, if that is empty) and @DATE@ today's date
 * as the Version command wants it ("13.12.2026"); a quote or backslash in
 * a value becomes "_" (the values land in string literals). Nothing else
 * changes.
 *
 * Texts (name, description) are ISO-8859-1. */

#include <stddef.h>
#include "aide/aide_project.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AideTemplateFile {
    const char *path;        /* in the project, relative to its root, '/' separated */
    int isSource;            /* added to project->sources */
    int isHeader;            /* added to project->headers */
    int open;                /* opened in the editor (editor.openFiles) */
    const char *data;
    size_t size;
} AideTemplateFile;

typedef struct AideTemplate {
    const char *id;          /* "cli-tool" */
    const char *nameDe, *nameEn;
    const char *descDe, *descEn;
    AideProjectLanguage language;
    AideOutputKind outputKind;
    AideProgramType programType;
    AideStartup startup;
    int stackSize;           /* 0 = keep the project's */
    const char *const *sdks;       /* registry ids, NULL-terminated */
    const char *const *libraries;  /* link libraries, NULL-terminated */
    const AideTemplateFile *files;
    int fileCount;
} AideTemplate;

/* The templates in menu order; *count gets their number. */
const AideTemplate *aide_template_list(int *count);
/* NULL if there is no template with that id */
const AideTemplate *aide_template_find(const char *id);

/* Sets what the template decides on p: language, output kind, program
 * type, startup, stack size (if the template names one), the SDK list
 * and the link libraries (both replaced). Name, binary and everything
 * else stay -- call it before the settings dialog, so the user sees and
 * may change the result. */
void aide_template_configure(const AideTemplate *t, AideProject *p);

/* Writes the template's files into root (creating directories), never
 * overwriting a file that exists, and lists sources/headers/open files
 * in p (once each). created, if not NULL, gets the relative path of
 * every file written. Returns 1, or 0 if a file could not be written
 * (the others are still written). */
int aide_template_write(const AideTemplate *t, AideProject *p, const char *root,
                        AideStrList *created);

/* One file of the template with @NAME@/@BINARY@/@DATE@ replaced, as
 * aide_template_write() writes it; malloc'd, *len its size. date NULL =
 * today. NULL when out of memory. */
char *aide_template_expand(const AideTemplateFile *f, const char *name, const char *binary,
                           const char *date, size_t *len);

/* The generated table (aide_templates_data.c). */
const AideTemplate *aide_templates_data(int *count);

#ifdef __cplusplus
}
#endif

#endif /* AIDE_TEMPLATES_H */
