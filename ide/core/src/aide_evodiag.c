#include "aide/aide_evodiag.h"
#include "aide/aide_evoparser.h"
#include "aide/aide_str.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

void aide_evodiag_init(AideEvoDiag *d)
{
    d->file = aide_strdup("");
    d->pending = NULL;
    d->pendingLine = 0;
}

void aide_evodiag_free(AideEvoDiag *d)
{
    free(d->file);
    free(d->pending);
    d->file = NULL;
    d->pending = NULL;
}

char *aide_evodiag_clean_line(const char *line)
{
    AideStr s;
    size_t i;

    aide_str_init(&s);
    for (i = 0; line[i]; ++i) {
        const unsigned char c = (unsigned char)line[i];
        if (c == '\r') {
            if (line[i + 1])
                aide_str_clear(&s);
        } else if ((c == 0x9b && !(i > 0 && (unsigned char)line[i - 1] >= 0x80)) /* not inside UTF-8 */
                   || (c == 0x1b && line[i + 1] == '[')) {
            if (c == 0x1b)
                ++i;
            while (line[i + 1] && !isalpha((unsigned char)line[i + 1]))
                ++i;
            if (line[i + 1])
                ++i;
        } else {
            aide_str_append_char(&s, (char)c);
        }
    }
    return aide_str_take(&s);
}

static void emit(AideIssueSeverity severity, const char *file, int line, const char *message,
                 AideEvoDiagFn fn, void *userdata)
{
    AideIssue issue;
    issue.severity = severity;
    issue.file = aide_strdup(file);
    issue.line = line;
    issue.message = aide_str_trim_dup(message);
    fn(&issue, userdata);
}

void aide_evodiag_finish(AideEvoDiag *d, AideEvoDiagFn fn, void *userdata)
{
    if (!d->pending)
        return;
    emit(AIDE_ISSUE_ERROR, d->file, d->pendingLine, d->pending, fn, userdata);
    free(d->pending);
    d->pending = NULL;
    d->pendingLine = 0;
}

static const char *after_prefix(const char *line, const char *prefix)
{
    const size_t n = strlen(prefix);
    return strncmp(line, prefix, n) == 0 ? line + n : NULL;
}

/* "[2/3] src/main.e" -> "src/main.e", NULL for every other line */
static const char *progress_file(const char *line)
{
    const char *p = line;
    if (*p++ != '[' || !isdigit((unsigned char)*p))
        return NULL;
    while (isdigit((unsigned char)*p)) ++p;
    if (*p++ != '/' || !isdigit((unsigned char)*p))
        return NULL;
    while (isdigit((unsigned char)*p)) ++p;
    if (*p++ != ']' || *p++ != ' ')
        return NULL;
    return aide_evo_is_source(p) ? p : NULL;
}

/* "... (line 3)" at the end of a warning; 0 if there is none */
static int trailing_line(const char *text, size_t *textLen)
{
    static const char mark[] = "(line ";
    const char *p = text, *found = NULL;
    while ((p = strstr(p, mark)) != NULL) {
        found = p;
        p += sizeof(mark) - 1;
    }
    *textLen = strlen(text);
    if (!found || !isdigit((unsigned char)found[sizeof(mark) - 1]))
        return 0;
    *textLen = (size_t)(found - text);
    return atoi(found + sizeof(mark) - 1);
}

/* "a(2),foo(5)": one warning each, so that each one can be jumped to */
static void emit_unreferenced(const AideEvoDiag *d, const char *p, AideEvoDiagFn fn, void *userdata)
{
    while (*p) {
        const char *name;
        size_t len;
        int line = 0;
        AideStr s;

        while (*p == ' ' || *p == ',') ++p;
        name = p;
        while (*p && *p != '(' && *p != ',') ++p;
        len = (size_t)(p - name);
        if (*p == '(') {
            line = atoi(p + 1);
            while (*p && *p != ',') ++p;
        }
        if (len == 0)
            continue;
        aide_str_init(&s);
        aide_str_append(&s, "unreferenced: ");
        aide_str_append_n(&s, name, len);
        emit(AIDE_ISSUE_WARNING, d->file, line, s.data, fn, userdata);
        aide_str_free(&s);
    }
}

void aide_evodiag_feed(AideEvoDiag *d, const char *rawLine, AideEvoDiagFn fn, void *userdata)
{
    char *line = aide_evodiag_clean_line(rawLine);
    const char *p;

    if (d->pending) {
        if ((p = after_prefix(line, "LINE ")) != NULL && isdigit((unsigned char)*p)) {
            d->pendingLine = atoi(p);
            free(line);
            return; /* a WITH: may follow */
        }
        if ((p = after_prefix(line, "WITH: ")) != NULL) {
            AideStr s;
            aide_str_init(&s);
            aide_str_append(&s, d->pending);
            aide_str_append(&s, ": ");
            aide_str_append(&s, p);
            free(d->pending);
            d->pending = aide_str_take(&s);
            aide_evodiag_finish(d, fn, userdata);
            free(line);
            return;
        }
        aide_evodiag_finish(d, fn, userdata);
    }

    if ((p = progress_file(line)) != NULL) {
        free(d->file);
        d->file = aide_strdup(p);
    } else if ((p = after_prefix(line, "ERROR: ")) != NULL) {
        d->pending = aide_strdup(p);
        d->pendingLine = 0;
    } else if ((p = after_prefix(line, "WARNING: ")) != NULL) {
        size_t len;
        const int n = trailing_line(p, &len);
        char *text = aide_strndup(p, len);
        emit(AIDE_ISSUE_WARNING, d->file, n, text, fn, userdata);
        free(text);
    } else if ((p = after_prefix(line, "UNREFERENCED: ")) != NULL) {
        emit_unreferenced(d, p, fn, userdata);
    } else if ((p = after_prefix(line, "[E-VO] ")) != NULL) {
        static const char err[] = ": error: ", warn[] = ": warning: ";
        const char *e = strstr(p, err);
        const char *at = e ? e : strstr(p, warn);
        if (at) {
            char *file = aide_strndup(p, (size_t)(at - p));
            emit(e ? AIDE_ISSUE_ERROR : AIDE_ISSUE_WARNING, file, 0,
                 at + (e ? sizeof(err) : sizeof(warn)) - 1, fn, userdata);
            free(file);
        }
    }
    free(line);
}
