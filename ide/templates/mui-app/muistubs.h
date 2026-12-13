/*
 * muistubs.h -- muimaster.library calls for vbcc.
 *
 * The MUI 3.8 SDK has only SAS/C pragmas and GCC inlines; vbcc ignores
 * the pragmas without a word, and every MUI_* call would end as an
 * "undefined symbol" at link time. These are vbcc's own kind of inline
 * stub (like the NDK's inline/dos_protos.h), with the LVOs from the
 * SDK's pragma/muimaster_lib.h. Include it after <libraries/mui.h>.
 */
#ifndef MUISTUBS_H
#define MUISTUBS_H

#include <libraries/mui.h>

extern struct Library *MUIMasterBase;

Object *__MUI_NewObjectA(__reg("a6") void *, __reg("a0") CONST_STRPTR classname,
                         __reg("a1") struct TagItem *tags) = "\tjsr\t-30(a6)";
#define MUI_NewObjectA(classname, tags) __MUI_NewObjectA(MUIMasterBase, (classname), (tags))

void __MUI_DisposeObject(__reg("a6") void *, __reg("a0") Object *obj) = "\tjsr\t-36(a6)";
#define MUI_DisposeObject(obj) __MUI_DisposeObject(MUIMasterBase, (obj))

LONG __MUI_RequestA(__reg("a6") void *, __reg("d0") APTR app, __reg("d1") APTR win,
                    __reg("d2") LONGBITS flags, __reg("a0") CONST_STRPTR title,
                    __reg("a1") CONST_STRPTR gadgets, __reg("a2") CONST_STRPTR format,
                    __reg("a3") APTR params) = "\tjsr\t-42(a6)";
#define MUI_RequestA(app, win, flags, title, gadgets, format, params) \
    __MUI_RequestA(MUIMasterBase, (app), (win), (flags), (title), (gadgets), (format), (params))

Object *__MUI_MakeObjectA(__reg("a6") void *, __reg("d0") LONG type,
                          __reg("a0") ULONG *params) = "\tjsr\t-120(a6)";
#define MUI_MakeObjectA(type, params) __MUI_MakeObjectA(MUIMasterBase, (type), (params))

/* the varargs forms the *Object macros of libraries/mui.h use (muistubs.c) */
Object *MUI_NewObject(char *classname, Tag tag1, ...);
LONG    MUI_Request(APTR app, APTR win, LONGBITS flags, char *title,
                    char *gadgets, char *format, ...);
Object *MUI_MakeObject(LONG type, ...);

#endif /* MUISTUBS_H */
