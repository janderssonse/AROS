/* Copyright (C) 2026, The AROS Development Team. All rights reserved. */

/* Host control. Include the extracted HandleEvents definition from
   workbench/libs/asl/basicfuncs.c, with deterministic ports and hooks. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef NDEBUG
#error This control requires assertions
#endif
typedef int BOOL;
typedef unsigned long ULONG;
typedef void *APTR;
enum { FALSE, TRUE, LDRET_FINISHED, IDCMP_MOUSEMOVE, IDCMP_NEWSIZE,
       IDCMP_REFRESHWINDOW, IDCMP_GADGETUP, IDCMP_MOUSEBUTTONS,
       LDCMD_LAYOUT, LDCMD_HANDLEEVENTS, LDCMD_HANDLEAPPWINDOW };
struct Message { int replies; };
struct MsgPort { int mp_SigBit; void *queue[7]; int next; };
struct Window { struct MsgPort *UserPort, *WindowPort; };
struct IntuiMessage { struct Message msg; struct Window *IDCMPWindow; int Class, result; };
struct AppMessage { struct Message msg; int result; };
struct IntReq { int ir_IntuiMsgFunc, ir_ReqType, ifr_HookFunc, ifr_Flags1; };
#define IntFileReq IntReq
struct LayoutData {
    struct IntReq *ld_IntReq;
    APTR ld_Req, ld_UserData, ld_ForeignerFiles;
    struct Window *ld_Window, *ld_Window2;
    struct MsgPort *ld_AppMsgPort;
    struct AppMessage *ld_AppMsg;
    struct IntuiMessage *ld_Event;
    int ld_Command;
};
struct AslReqInfo;
struct AslBase_intern;
static int calls, waits, foreign, layouts, refreshes;
#define EnterFunc(...)
#define ReturnBool(label, value) return (value)
#define Wait(bits) (assert(++waits == 1), (bits))
#define GetMsg(port) ((port)->queue[(port)->next++])
#define ReplyMsg(m) assert(++(m)->replies == 1)
#define ASL_FileRequest 1
#define FRF_INTUIFUNC 1
#define DoASLIntuiMsgFunc(intreq,req,msg) ((void)(req), ++foreign)
#define DoASLHookFunc(...) abort()
#define BeginRefresh(...) assert(refreshes == 0)
#define EndRefresh(...) (++refreshes)
#define ActivateWindow(...)
#define RefreshGadgets(...)
#define FRDropFromDifferentDrawersRequester(...) abort()
#define MyFreeVecPooled(...) abort()
#define CallHookPkt(h,ld,b) ((ld)->ld_Command == LDCMD_LAYOUT ? ++layouts : \
    (++calls, (ld)->ld_Command == LDCMD_HANDLEAPPWINDOW ? \
    (ld)->ld_AppMsg->result : (ld)->ld_Event->result))
#include "events.inc"

int main(void)
{
    int failures = 0;
    for (int result = 0; result <= 2; result += 2)
    for (int tail = 0; tail <= 2; ++tail)
    for (int source = 0; source < 3; ++source) {
        struct MsgPort win = {0}, app = {.mp_SigBit = 1};
        struct Window w = {&win}, parent = {0};
        struct IntReq req = {.ir_IntuiMsgFunc = 1};
        struct LayoutData ld = {.ld_IntReq = &req, .ld_Window = &w, .ld_AppMsgPort = &app};
        struct IntuiMessage before = {{0}, &w, IDCMP_MOUSEBUTTONS, TRUE};
        struct IntuiMessage first = {{0}, &w, IDCMP_GADGETUP, result};
        struct IntuiMessage later = {{0}, &w, IDCMP_MOUSEBUTTONS, tail};
        struct IntuiMessage other = {{0}, &parent, IDCMP_GADGETUP, TRUE};
        struct IntuiMessage layout = {{0}, &w, IDCMP_NEWSIZE, TRUE};
        struct IntuiMessage refresh = {{0}, &w, IDCMP_REFRESHWINDOW, TRUE};
        struct AppMessage drop = {{0}, result}, second = {{0}, tail};
        win.queue[0] = &before;
        win.queue[1] = &other;
        if (source < 2) {
            win.queue[2] = &first;
        } else {
            app.queue[0] = &drop;
        }
        if (!source) {
            win.queue[1] = &first;
            win.queue[2] = &later;
            win.queue[3] = &other;
            win.queue[4] = &layout;
            win.queue[5] = &refresh;
        } else {
            app.queue[source - 1] = &second;
        }
        calls = waits = foreign = 0;
        layouts = refreshes = 0;
        int got = HandleEvents(&ld, NULL, NULL);
        assert(before.msg.replies && other.msg.replies && foreign == 1);
        assert(source < 2 ? first.msg.replies : drop.msg.replies);
        assert(source ? second.msg.replies : later.msg.replies);
        if (!source) {
            assert(layout.msg.replies && refresh.msg.replies);
            assert(layouts == 1 && refreshes == 1);
        }
        if (got != !!result || calls != 2) {
            printf("source=%d first=%d tail=%d returned=%d calls=%d\n",
                   source, result, tail, got, calls);
            ++failures;
        }
    }
    return failures != 0;
}
