/*
 * muistubs.c -- the varargs MUI_* calls for muistubs.h. On the m68k the
 * arguments after the last named one lie on the stack in order, so their
 * address is already the tag list (the MUI SDK's DLib stubs do the same).
 */
#include <libraries/mui.h>
#include "muistubs.h"

Object *MUI_NewObject(char *classname, Tag tag1, ...)
{
    return MUI_NewObjectA(classname, (struct TagItem *)&tag1);
}

LONG MUI_Request(APTR app, APTR win, LONGBITS flags, char *title,
                 char *gadgets, char *format, ...)
{
    return MUI_RequestA(app, win, flags, title, gadgets, format,
                        (APTR)(((ULONG)&format) + sizeof(format)));
}

Object *MUI_MakeObject(LONG type, ...)
{
    return MUI_MakeObjectA(type, (ULONG *)(((ULONG)&type) + sizeof(type)));
}
