/*
 * @NAME@ -- a commodity.
 *
 * Started from the AmiDevIDE template "commodity": it registers with
 * commodities.library, reacts to a hotkey, and can be enabled, disabled
 * and removed with the Exchange program. Tooltypes (or Shell arguments):
 *   CX_PRIORITY=0       its priority among the commodities
 *   CX_POPKEY=ctrl alt h  the hotkey
 * Start it from the Shell with "run @BINARY@" or from Workbench.
 */
#include <exec/types.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <libraries/commodities.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/commodities.h>
#include <clib/alib_protos.h>   /* HotKey, ArgArrayInit, ... (amiga.lib) */

struct Library *CxBase;
struct Library *IconBase;      /* ArgArrayInit() reads tooltypes with it */

const char version[] = "$VER: @BINARY@ 1.0 (@DATE@)";

#define EVT_HOTKEY 1L

static struct NewBroker newBroker = {
    NB_VERSION,
    (STRPTR)"@NAME@",                      /* name: unique, at most 23 characters */
    (STRPTR)"@NAME@ 1.0",                  /* title */
    (STRPTR)"A commodity made with AmiDevIDE",
    NBU_UNIQUE | NBU_NOTIFY,
    0, 0, NULL, 0
};

/* Started from Workbench there is no console: say things only when there
 * is one (DisplayBeep() or a requester would be the Workbench way). */
static void say(const char *text)
{
    if (Output())
        PutStr((STRPTR)text);
}

/* What the hotkey does: replace this with the real work. */
static void hotkey_pressed(void)
{
    say("@NAME@: hotkey pressed\n");
}

int main(int argc, char **argv)
{
    struct MsgPort *port = NULL;
    CxObj *broker = NULL, *filter;
    STRPTR *tooltypes;
    STRPTR popkey;
    int rc = RETURN_FAIL, running = 1;

    CxBase = OpenLibrary((STRPTR)"commodities.library", 37);
    IconBase = OpenLibrary((STRPTR)"icon.library", 37);
    if (!CxBase || !IconBase)
        goto out;

    tooltypes = (STRPTR *)ArgArrayInit(argc, (CONST_STRPTR *)argv);
    newBroker.nb_Pri = (BYTE)ArgInt((CONST_STRPTR *)tooltypes, (STRPTR)"CX_PRIORITY", 0);
    popkey = ArgString((CONST_STRPTR *)tooltypes, (STRPTR)"CX_POPKEY", (STRPTR)"ctrl alt h");

    port = CreateMsgPort();
    if (!port)
        goto args;
    newBroker.nb_Port = port;
    broker = CxBroker(&newBroker, NULL);   /* NULL also when it runs already */
    if (!broker)
        goto args;

    filter = HotKey(popkey, port, EVT_HOTKEY);
    AttachCxObj(broker, filter);
    if (CxObjError(filter)) {
        if (Output())
            Printf((STRPTR)"@BINARY@: bad hotkey \"%s\"\n", popkey);
        goto args;
    }
    ActivateCxObj(broker, 1L);
    rc = RETURN_OK;

    while (running) {
        ULONG sigs = Wait((1UL << port->mp_SigBit) | SIGBREAKF_CTRL_C);
        CxMsg *msg;
        if (sigs & SIGBREAKF_CTRL_C)
            running = 0;
        while ((msg = (CxMsg *)GetMsg(port)) != NULL) {
            ULONG type = CxMsgType(msg);
            LONG id = CxMsgID(msg);
            ReplyMsg((struct Message *)msg);
            if (type == CXM_IEVENT && id == EVT_HOTKEY) {
                hotkey_pressed();
            } else if (type == CXM_COMMAND) {
                switch (id) {
                case CXCMD_DISABLE:   ActivateCxObj(broker, 0L); break;
                case CXCMD_ENABLE:    ActivateCxObj(broker, 1L); break;
                case CXCMD_KILL:      running = 0; break;
                case CXCMD_UNIQUE:    running = 0; break;   /* started a second time: ends */
                default: break;
                }
            }
        }
    }

args:
    if (broker) DeleteCxObjAll(broker);   /* the hotkey filter goes with it */
    if (port) {
        struct Message *m;
        while ((m = GetMsg(port)) != NULL)
            ReplyMsg(m);
        DeleteMsgPort(port);
    }
    ArgArrayDone();
out:
    if (IconBase) CloseLibrary(IconBase);
    if (CxBase) CloseLibrary(CxBase);
    return rc;
}
