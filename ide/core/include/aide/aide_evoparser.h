#ifndef AIDE_EVOPARSER_H
#define AIDE_EVOPARSER_H

/* Amiga E as the compiler E-VO reads it (other E compilers are not
 * supported): the declarations for the symbol outline, and what the build
 * needs to know about a source -- is it a module, and which modules does
 * it import. Not a grammar; statements are recognised by their first
 * words, comments and strings are skipped properly.
 *
 *   PROC name(...) [OF object]   -> AIDE_SYM_FUNCTION (scope: the object)
 *   OBJECT name ... ENDOBJECT    -> AIDE_SYM_STRUCT and its members
 *   CONST / ENUM / SET / #define -> AIDE_SYM_DEFINE
 *   DEF outside a PROC           -> AIDE_SYM_VARIABLE
 *   label:                       -> AIDE_SYM_LABEL
 */

#include "aide/aide_str.h"
#include "aide/aide_symbol.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AideEvoParseResult {
    AideSymbolList symbols;
    /* MODULE '...' as written, without quotes: "*util/calc" is relative
     * to the source's directory, "exec/memory" lives in emodules:. */
    AideStrList modules;
    int isModule; /* the source says OPT MODULE */
} AideEvoParseResult;

void aide_evoparser_result_init(AideEvoParseResult *r);
void aide_evoparser_result_free(AideEvoParseResult *r);

/* `out` must be initialised; the results are added to it. */
void aide_evoparser_parse(const char *text, const char *absoluteFilePath,
                          AideEvoParseResult *out);

/* Is this an E source, by its name (.e, any case)? */
int aide_evo_is_source(const char *path);

#ifdef __cplusplus
}
#endif

#endif /* AIDE_EVOPARSER_H */
