/*
 * @NAME@ -- a MUI program.
 *
 * Started from the AmiDevIDE template "mui-app": one window with a text,
 * a string gadget and a button, a menu with About and Quit, and a clean
 * exit in every case. Needs MUI 3.8 (muimaster.library 19) or newer.
 */
#include <exec/types.h>
#include <libraries/mui.h>
#include <libraries/gadtools.h>
#include <libraries/iffparse.h>   /* MAKE_ID */
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <clib/alib_protos.h>     /* DoMethod (amiga.lib) */
#include "muistubs.h"              /* MUI calls for vbcc */

struct IntuitionBase *IntuitionBase;   /* vbcc's startup opens only dos */
struct Library *MUIMasterBase;

const char version[] = "$VER: @BINARY@ 1.0 (@DATE@)";

enum { ID_ABOUT = 1, ID_GREET };

static struct NewMenu menu[] = {
    { NM_TITLE, (STRPTR)"Project",  0,   0, 0, 0 },
    { NM_ITEM,  (STRPTR)"About...", (STRPTR)"?", 0, 0, (APTR)ID_ABOUT },
    { NM_ITEM,  NM_BARLABEL,         0,   0, 0, 0 },
    { NM_ITEM,  (STRPTR)"Quit",     (STRPTR)"Q", 0, 0, (APTR)MUIV_Application_ReturnID_Quit },
    { NM_END,   0,                   0,   0, 0, 0 },
};

int main(void)
{
    Object *app, *win, *text, *name, *greet;
    ULONG sigs = 0;
    int rc = RETURN_FAIL;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    MUIMasterBase = OpenLibrary((STRPTR)MUIMASTER_NAME, 19);
    if (!IntuitionBase || !MUIMasterBase) {
        PutStr((STRPTR)"@BINARY@: needs MUI 3.8 or newer\n");
        goto out;
    }

    app = ApplicationObject,
        MUIA_Application_Title,       "@NAME@",
        MUIA_Application_Version,     version,
        MUIA_Application_Description, "A MUI program",
        MUIA_Application_Menustrip,   MUI_MakeObject(MUIO_MenustripNM, menu, 0),
        SubWindow, win = WindowObject,
            MUIA_Window_Title, "@NAME@",
            MUIA_Window_ID,    MAKE_ID('M', 'A', 'I', 'N'),
            WindowContents, VGroup,
                Child, text = TextObject, TextFrame,
                    MUIA_Text_Contents, "\33cHello, Amiga!",
                End,
                Child, HGroup,
                    Child, Label2("Name:"),
                    Child, name = StringObject, StringFrame,
                        MUIA_CycleChain, 1,
                    End,
                End,
                Child, greet = SimpleButton("_Greet"),
            End,
        End,
    End;
    if (!app) {
        PutStr((STRPTR)"@BINARY@: cannot create the window\n");
        goto out;
    }
    set(greet, MUIA_CycleChain, 1);

    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    DoMethod(greet, MUIM_Notify, MUIA_Pressed, FALSE,
             app, 2, MUIM_Application_ReturnID, ID_GREET);
    DoMethod(name, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime,
             app, 2, MUIM_Application_ReturnID, ID_GREET);

    set(win, MUIA_Window_Open, TRUE);
    rc = RETURN_OK;
    for (;;) {
        LONG id = (LONG)DoMethod(app, MUIM_Application_NewInput, &sigs);
        if (id == MUIV_Application_ReturnID_Quit)
            break;
        if (id == ID_ABOUT) {
            MUI_Request(app, win, 0, "About", "_OK", "@NAME@ 1.0\nMade with AmiDevIDE");
        } else if (id == ID_GREET) {
            static char buf[120];
            STRPTR who = NULL;
            get(name, MUIA_String_Contents, &who);
            if (who && *who) {
                int i = 0;
                const char *p = "\33cHello, ";
                while (*p && i < 100) buf[i++] = *p++;
                while (*who && i < 117) buf[i++] = *who++;
                buf[i++] = '!';
                buf[i] = '\0';
                set(text, MUIA_Text_Contents, buf);
            }
        }
        if (sigs) {
            sigs = Wait(sigs | SIGBREAKF_CTRL_C);
            if (sigs & SIGBREAKF_CTRL_C)
                break;
        }
    }
    set(win, MUIA_Window_Open, FALSE);
    MUI_DisposeObject(app);   /* disposes the window and everything in it */

out:
    if (MUIMasterBase) CloseLibrary(MUIMasterBase);
    if (IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
    return rc;
}
