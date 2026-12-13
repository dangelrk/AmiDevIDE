/*
 * @NAME@ -- a Shell command.
 *
 * Started from the AmiDevIDE template "cli-tool": the arguments come from
 * ReadArgs() (so "@BINARY@ ?" shows the template), Ctrl-C stops it, and
 * the return code tells a script how it went (0 OK, 5 WARN, 20 FAIL).
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>

/* "Version @BINARY@" shows this */
const char version[] = "$VER: @BINARY@ 1.0 (@DATE@)";

/* Change TEMPLATE and the enum together: one entry per keyword. */
#define TEMPLATE "FILE/A,COUNT/N,VERBOSE/S"
enum { ARG_FILE, ARG_COUNT, ARG_VERBOSE, ARG_MAX };

int main(void)
{
    LONG args[ARG_MAX];
    struct RDArgs *rda;
    LONG count = 1, i;
    int rc = RETURN_OK;

    for (i = 0; i < ARG_MAX; i++)
        args[i] = 0;
    rda = ReadArgs(TEMPLATE, args, NULL);
    if (!rda) {
        PrintFault(IoErr(), "@BINARY@");
        return RETURN_FAIL;
    }
    if (args[ARG_COUNT])
        count = *(LONG *)args[ARG_COUNT];   /* /N arguments are pointers */

    for (i = 0; i < count; i++) {
        if (CheckSignal(SIGBREAKF_CTRL_C)) {
            PrintFault(ERROR_BREAK, "@BINARY@");
            rc = RETURN_WARN;
            break;
        }
        if (args[ARG_VERBOSE])
            Printf("%ld: ", i + 1);
        Printf("%s\n", (STRPTR)args[ARG_FILE]);
    }

    FreeArgs(rda);
    return rc;
}
