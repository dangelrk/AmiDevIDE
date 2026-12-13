/* aide_templates.c -- see aide_templates.h. */
#include "aide/aide_templates.h"
#include "aide/aide_fs.h"
#include "aide/aide_str.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const AideTemplate *aide_template_list(int *count)
{
    return aide_templates_data(count);
}

const AideTemplate *aide_template_find(const char *id)
{
    int n, i;
    const AideTemplate *all = aide_templates_data(&n);
    if (!id)
        return NULL;
    for (i = 0; i < n; ++i)
        if (strcmp(all[i].id, id) == 0)
            return &all[i];
    return NULL;
}

static void set_list(AideStrList *l, const char *const *items)
{
    aide_strlist_clear(l);
    for (; items && *items; ++items)
        aide_strlist_push(l, *items);
}

void aide_template_configure(const AideTemplate *t, AideProject *p)
{
    p->language = t->language;
    p->output.kind = t->outputKind;
    p->program.type = t->programType;
    p->linker.startup = t->startup;
    if (t->stackSize > 0)
        p->program.stackSize = t->stackSize;
    set_list(&p->sdks.selected, t->sdks);
    set_list(&p->linker.libraries, t->libraries);
}

/* appends n bytes of s to the growing buffer *buf (size *len, room *cap) */
static int put(char **buf, size_t *len, size_t *cap, const char *s, size_t n)
{
    if (*len + n + 1 > *cap) {
        size_t nc = (*cap ? *cap * 2 : 256);
        char *nb;
        while (nc < *len + n + 1)
            nc *= 2;
        nb = (char *)realloc(*buf, nc);
        if (!nb)
            return 0;
        *buf = nb;
        *cap = nc;
    }
    memcpy(*buf + *len, s, n);
    *len += n;
    (*buf)[*len] = '\0';
    return 1;
}

char *aide_template_expand(const AideTemplateFile *f, const char *name, const char *binary,
                           const char *date, size_t *len)
{
    char today[16];
    char *buf = NULL;
    size_t blen = 0, cap = 0, i = 0, run = 0;

    if (!date) {
        time_t now = time(NULL);
        struct tm *tm = localtime(&now);
        if (tm)
            sprintf(today, "%d.%d.%d", tm->tm_mday, tm->tm_mon + 1, tm->tm_year + 1900);
        else
            strcpy(today, "1.1.2026");
        date = today;
    }
    if (!name)
        name = "";
    if (!binary || !*binary)
        binary = name;

    if (!put(&buf, &blen, &cap, "", 0))
        return NULL;
    while (i < f->size) {
        const char *rep = NULL;
        size_t skip = 0;
        if (f->data[i] == '@') {
            const char *rest = f->data + i;
            size_t left = f->size - i;
            if (left >= 6 && memcmp(rest, "@NAME@", 6) == 0)        { rep = name;   skip = 6; }
            else if (left >= 8 && memcmp(rest, "@BINARY@", 8) == 0) { rep = binary; skip = 8; }
            else if (left >= 6 && memcmp(rest, "@DATE@", 6) == 0)  { rep = date;   skip = 6; }
        }
        if (rep) {
            const char *r;
            if (!put(&buf, &blen, &cap, f->data + run, i - run)) {
                free(buf);
                return NULL;
            }
            /* the values land inside C and BASIC string literals: a quote
             * or a backslash would break them, so those become '_' */
            for (r = rep; *r; ++r) {
                char c = (*r == '"' || *r == '\\') ? '_' : *r;
                if (!put(&buf, &blen, &cap, &c, 1)) {
                    free(buf);
                    return NULL;
                }
            }
            i += skip;
            run = i;
        } else {
            ++i;
        }
    }
    if (!put(&buf, &blen, &cap, f->data + run, f->size - run)) {
        free(buf);
        return NULL;
    }
    *len = blen;
    return buf;
}

static int list_has(const AideStrList *l, const char *s)
{
    size_t i;
    for (i = 0; i < l->count; ++i)
        if (strcmp(l->items[i], s) == 0)
            return 1;
    return 0;
}

static void push_once(AideStrList *l, const char *s)
{
    if (!list_has(l, s))
        aide_strlist_push(l, s);
}

int aide_template_write(const AideTemplate *t, AideProject *p, const char *root,
                        AideStrList *created)
{
    int i, ok = 1;

    for (i = 0; i < t->fileCount; ++i) {
        const AideTemplateFile *f = &t->files[i];
        char *abs = aide_fs_join(root, f->path);
        if (!abs) {
            ok = 0;
            continue;
        }
        if (!aide_fs_exists(abs)) {
            char *slash = strrchr(abs, '/');
            size_t len = 0;
            char *data;
            FILE *out;
            int written = 0;
            if (slash) {   /* the file's directory */
                *slash = '\0';
                aide_fs_mkpath(abs);
                *slash = '/';
            }
            data = aide_template_expand(f, p->name, p->output.binary, NULL, &len);
            out = data ? fopen(abs, "wb") : NULL;
            if (out) {
                written = fwrite(data, 1, len, out) == len;
                if (fclose(out) != 0)
                    written = 0;
            }
            free(data);
            if (!written) {
                ok = 0;
                free(abs);
                continue;
            }
            if (created)
                aide_strlist_push(created, f->path);
        }
        free(abs);
        /* listed even when the file was there already: it is the
         * template's file, and listing twice never happens */
        if (f->isSource)
            push_once(&p->sources, f->path);
        if (f->isHeader)
            push_once(&p->headers, f->path);
        if (f->open) {
            push_once(&p->editor.openFiles, f->path);
            if (!p->editor.activeFile || !*p->editor.activeFile) {
                free(p->editor.activeFile);
                p->editor.activeFile = aide_strdup(f->path);
            }
        }
    }
    return ok;
}
