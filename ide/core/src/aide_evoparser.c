#include "aide/aide_evoparser.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* What a string or comment is replaced with in the masked text. */
#define MASKED '\001'

void aide_evoparser_result_init(AideEvoParseResult *r)
{
    aide_symbollist_init(&r->symbols);
    aide_strlist_init(&r->modules);
    r->isModule = 0;
}

void aide_evoparser_result_free(AideEvoParseResult *r)
{
    aide_symbollist_free(&r->symbols);
    aide_strlist_free(&r->modules);
    r->isModule = 0;
}

int aide_evo_is_source(const char *path)
{
    const char *dot = strrchr(path, '.');
    return dot && aide_str_ieq(dot, ".e");
}

/* A copy of the text with comments blanked and the contents of strings
 * masked, every character in its old place. Block comments nest in E; a
 * string ends at the end of its line at the latest. */
static char *mask_text(const char *text)
{
    char *m = aide_strdup(text);
    size_t i = 0;

    while (m[i]) {
        if (m[i] == '\r') {
            m[i++] = ' ';
        } else if ((m[i] == '-' && m[i + 1] == '>') || (m[i] == '/' && m[i + 1] == '/')) {
            while (m[i] && m[i] != '\n')
                m[i++] = ' ';
        } else if (m[i] == '/' && m[i + 1] == '*') {
            int depth = 0;
            while (m[i]) {
                if (m[i] == '/' && m[i + 1] == '*') {
                    ++depth;
                    m[i] = m[i + 1] = ' ';
                    i += 2;
                } else if (m[i] == '*' && m[i + 1] == '/') {
                    --depth;
                    m[i] = m[i + 1] = ' ';
                    i += 2;
                    if (depth == 0)
                        break;
                } else {
                    if (m[i] != '\n')
                        m[i] = ' ';
                    ++i;
                }
            }
        } else if (m[i] == '\'' || m[i] == '"') {
            const char quote = m[i++];
            while (m[i] && m[i] != '\n' && m[i] != quote) {
                if (m[i] == '\\' && m[i + 1] && m[i + 1] != '\n')
                    m[i++] = MASKED;
                m[i++] = MASKED;
            }
            if (m[i] == quote)
                ++i;
        } else {
            ++i;
        }
    }
    return m;
}

static int is_ident_start(char c) { return isalpha((unsigned char)c) || c == '_'; }
static int is_ident(char c) { return isalnum((unsigned char)c) || c == '_'; }

static size_t skip_space(const char *m, size_t p, size_t end)
{
    while (p < end && (m[p] == ' ' || m[p] == '\t' || m[p] == '\n'))
        ++p;
    return p;
}

/* Is `word` at p, as a whole word? Then the place after it, else 0.
 * E keywords are upper case, and case counts. */
static size_t match_word(const char *m, size_t p, size_t end, const char *word)
{
    size_t n = strlen(word);
    if (p + n > end || strncmp(m + p, word, n) != 0)
        return 0;
    if (p + n < end && is_ident(m[p + n]))
        return 0;
    return p + n;
}

static size_t ident_end(const char *m, size_t p, size_t end)
{
    while (p < end && is_ident(m[p]))
        ++p;
    return p;
}

static int line_at(const char *m, size_t from, size_t to, int line)
{
    for (; from < to; ++from)
        if (m[from] == '\n')
            ++line;
    return line;
}

static AideSymbol *push_symbol(AideEvoParseResult *out, const char *m, size_t from, size_t to,
                               AideSymbolKind kind, const char *file, int line)
{
    AideSymbol *s = aide_symbollist_push_new(&out->symbols);
    free(s->name);
    s->name = aide_strndup(m + from, to - from);
    s->kind = kind;
    free(s->file);
    s->file = aide_strdup(file);
    s->line = line;
    return s;
}

/* The end of the list item at p: the next comma outside brackets. */
static size_t item_end(const char *m, size_t p, size_t end)
{
    int depth = 0;
    for (; p < end; ++p) {
        const char c = m[p];
        if (c == '(' || c == '[' || c == '{') ++depth;
        else if (c == ')' || c == ']' || c == '}') --depth;
        else if (c == ',' && depth <= 0) break;
    }
    return p;
}

/* "a, b=1, c[10]:ARRAY OF INT": one symbol per item. withType keeps what
 * follows the ':' as the signature; scope is the OBJECT of a member. */
static void push_list(AideEvoParseResult *out, const char *text, const char *m, size_t p, size_t end,
                      AideSymbolKind kind, const char *file, int line, int withType,
                      const char *scope)
{
    size_t counted = p;

    while (p < end) {
        const size_t stop = item_end(m, p, end);
        const size_t name = skip_space(m, p, stop);
        if (name < stop && is_ident_start(m[name])) {
            const size_t nameEnd = ident_end(m, name, stop);
            AideSymbol *s;
            line = line_at(m, counted, name, line);
            counted = name;
            s = push_symbol(out, text, name, nameEnd, kind, file, line);
            if (withType) {
                size_t c = nameEnd;
                while (c < stop && m[c] != ':')
                    ++c;
                if (c < stop) {
                    char *raw = aide_strndup(text + c + 1, stop - c - 1);
                    free(s->signature);
                    s->signature = aide_str_trim_dup(raw);
                    free(raw);
                }
            }
            if (scope) {
                free(s->scope);
                s->scope = aide_strdup(scope);
            }
        }
        p = stop + 1;
    }
}

static void parse_module_line(AideEvoParseResult *out, const char *text, const char *m,
                              size_t p, size_t end)
{
    while (p < end) {
        if (m[p] == '\'') {
            const size_t from = ++p;
            while (p < end && m[p] == MASKED)
                ++p;
            if (p > from)
                aide_strlist_push_n(&out->modules, text + from, p - from);
        }
        ++p;
    }
}

typedef struct EvoState {
    int inProc;
    int inObject;
    AideStr object; /* its name, while inObject */
} EvoState;

/* PROC name(args) [OF object] [IS ...] */
static void parse_proc(AideEvoParseResult *out, const char *text, const char *m, size_t p,
                       size_t end, const char *file, int line, EvoState *st)
{
    const size_t name = skip_space(m, p, end);
    const size_t nameEnd = ident_end(m, name, end);
    size_t q = skip_space(m, nameEnd, end), after;
    int oneLine = 0;
    AideSymbol *s;

    if (nameEnd == name)
        return;
    if (q < end && m[q] == '(') {
        int depth = 0;
        for (; q < end; ++q) {
            if (m[q] == '(') ++depth;
            else if (m[q] == ')' && --depth == 0) { ++q; break; }
        }
    } else {
        q = nameEnd;
    }
    s = push_symbol(out, text, name, nameEnd, AIDE_SYM_FUNCTION, file, line);
    free(s->signature);
    s->signature = aide_strndup(text + name, q - name);

    q = skip_space(m, q, end);
    after = match_word(m, q, end, "OF");
    if (after) {
        const size_t obj = skip_space(m, after, end);
        const size_t objEnd = ident_end(m, obj, end);
        free(s->scope);
        s->scope = aide_strndup(text + obj, objEnd - obj);
        q = objEnd;
    }
    for (; q < end; ++q)
        if ((q == 0 || !is_ident(m[q - 1])) && match_word(m, q, end, "IS"))
            oneLine = 1;
    st->inProc = !oneLine;
}

static void parse_statement(AideEvoParseResult *out, const char *text, const char *m, size_t p,
                            size_t end, const char *file, int line, EvoState *st)
{
    size_t q;

    if (m[p] == '#') {
        q = match_word(m, skip_space(m, p + 1, end), end, "define");
        if (q) {
            const size_t name = skip_space(m, q, end);
            const size_t nameEnd = ident_end(m, name, end);
            if (nameEnd > name)
                push_symbol(out, text, name, nameEnd, AIDE_SYM_DEFINE, file, line);
        }
        return;
    }

    if (st->inObject) {
        if (match_word(m, p, end, "ENDOBJECT")) {
            st->inObject = 0;
            return;
        }
        if ((q = match_word(m, p, end, "PUBLIC")) != 0 || (q = match_word(m, p, end, "PRIVATE")) != 0)
            p = skip_space(m, q, end);
        if (match_word(m, p, end, "UNION") || match_word(m, p, end, "ENDUNION")
            || match_word(m, p, end, "PROC"))
            return;
        push_list(out, text, m, p, end, AIDE_SYM_STRUCT_MEMBER, file, line, 1, st->object.data);
        return;
    }

    if (match_word(m, p, end, "ENDPROC")) {
        st->inProc = 0;
        return;
    }
    if ((q = match_word(m, p, end, "EXPORT")) != 0)
        p = skip_space(m, q, end);

    if ((q = match_word(m, p, end, "PROC")) != 0) {
        parse_proc(out, text, m, q, end, file, line, st);
    } else if ((q = match_word(m, p, end, "OBJECT")) != 0) {
        const size_t name = skip_space(m, q, end);
        const size_t nameEnd = ident_end(m, name, end);
        if (nameEnd > name) {
            push_symbol(out, text, name, nameEnd, AIDE_SYM_STRUCT, file, line);
            aide_str_clear(&st->object);
            aide_str_append_n(&st->object, text + name, nameEnd - name);
            st->inObject = 1;
        }
    } else if ((q = match_word(m, p, end, "CONST")) != 0 || (q = match_word(m, p, end, "ENUM")) != 0
               || (q = match_word(m, p, end, "SET")) != 0) {
        push_list(out, text, m, q, end, AIDE_SYM_DEFINE, file, line, 0, NULL);
    } else if ((q = match_word(m, p, end, "DEF")) != 0) {
        if (!st->inProc)
            push_list(out, text, m, q, end, AIDE_SYM_VARIABLE, file, line, 1, NULL);
    } else if ((q = match_word(m, p, end, "MODULE")) != 0) {
        parse_module_line(out, text, m, q, end);
    } else if ((q = match_word(m, p, end, "OPT")) != 0) {
        for (; q < end; ++q)
            if (!is_ident(m[q - 1]) && match_word(m, q, end, "MODULE"))
                out->isModule = 1;
    } else if (is_ident_start(m[p])) {
        const size_t nameEnd = ident_end(m, p, end);
        /* "label:" alone; "x:=1" is an assignment */
        if (nameEnd < end && m[nameEnd] == ':' && skip_space(m, nameEnd + 1, end) == end)
            push_symbol(out, text, p, nameEnd, AIDE_SYM_LABEL, file, line);
    }
}

void aide_evoparser_parse(const char *text, const char *absoluteFilePath, AideEvoParseResult *out)
{
    char *m = mask_text(text);
    size_t i, start = 0;
    int line = 1;
    char last = 0; /* last character that is not a space */
    EvoState st;

    st.inProc = 0;
    st.inObject = 0;
    aide_str_init(&st.object);

    for (i = 0;; ++i) {
        const char c = m[i];
        int ends = (c == '\0' || c == ';');

        /* a line ending in a comma or an operator goes on in the next one;
         * a preprocessor line never does */
        if (c == '\n') {
            const size_t first = skip_space(m, start, i);
            ends = last == 0 || !strchr(",+-*/=([", last) || m[first] == '#';
        }
        if (ends) {
            const size_t p = skip_space(m, start, i);
            if (p < i)
                parse_statement(out, text, m, p, i, absoluteFilePath,
                                line_at(m, start, p, line), &st);
            if (c == '\0')
                break;
            line = line_at(m, start, i + 1, line);
            start = i + 1;
            last = 0;
        } else if (c != ' ' && c != '\t' && c != '\n') {
            last = c;
        }
    }

    aide_str_free(&st.object);
    free(m);
}
