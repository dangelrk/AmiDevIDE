#ifndef AIDE_EVODIAG_H
#define AIDE_EVODIAG_H

/* Reads the diagnostics of E-VO out of the build output. Unlike vc and
 * vasm it needs a state: E-VO names no file (the Makefile's progress line
 * "[2/3] src/main.e" does), and an error takes two or three lines:
 *
 *   ERROR: unknown identifier
 *   LINE 4:   IF x=1 THEN y:=2
 *   WITH: <object>                                    (not always)
 *   WARNING: suspicious use of "=" in void expression(s). (line 3)
 *   UNREFERENCED: a(2),foo(5)                         (name and line)
 *
 * Notes of the Makefile itself (aide_makegen_evo.c) look like
 *   [E-VO] src/a.e: error: text        or  warning: text
 */

#include "aide/aide_issue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AideEvoDiag {
    char *file;    /* source being compiled, "" if unknown */
    char *pending; /* message of an error not yet reported, or NULL */
    int pendingLine;
} AideEvoDiag;

/* Called for every issue; the callee owns it (aide_issue_release()). */
typedef void (*AideEvoDiagFn)(AideIssue *issue, void *userdata);

void aide_evodiag_init(AideEvoDiag *d);
void aide_evodiag_free(AideEvoDiag *d);

/* One line of output, as it comes or already cleaned. */
void aide_evodiag_feed(AideEvoDiag *d, const char *line, AideEvoDiagFn fn, void *userdata);
/* The build is over: reports what is still pending. */
void aide_evodiag_finish(AideEvoDiag *d, AideEvoDiagFn fn, void *userdata);

/* E-VO's output is made for a console: progress counters overwritten with
 * CR, colours in the source line of an error. Returns the line as it would
 * remain visible, without escape sequences; freshly malloc'd. */
char *aide_evodiag_clean_line(const char *line);

#ifdef __cplusplus
}
#endif

#endif /* AIDE_EVODIAG_H */
