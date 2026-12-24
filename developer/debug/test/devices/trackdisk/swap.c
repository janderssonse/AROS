/* Copyright (C) 2026, The AROS Development Team. All rights reserved.
 *
 * Manual DF0: test. Use DD OFS disks labelled FirstOFS and SecondOFS.
 * Eject after the first line and insert SecondOFS after "empty".
 * Each change must be detected within about 30 seconds.
 */
#include <devices/trackdisk.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <string.h>

static UBYTE block[512];

static LONG request(struct IOStdReq *io, UWORD cmd)
{
    io->io_Command = cmd;
    io->io_Data = block;
    io->io_Length = cmd == CMD_READ ? 512 : 0;
    io->io_Offset = cmd == CMD_READ ? 880 * 512 : 0;
    if (DoIO((struct IORequest *)io))
        return -1;
    return io->io_Actual;
}

static BOOL checkRoot(struct IOStdReq *io, const char *expected)
{
    LONG count = request(io, TD_CHANGENUM);
    if (count < 0 || request(io, CMD_READ) != 512 || block[432] > 30) {
        PutStr("read failed\n");
        return FALSE;
    }
    block[433 + block[432]] = 0;
    Printf("%ld %s\n", count, (IPTR)(block + 433));
    Flush(Output());
    return block[432] == strlen(expected) && !memcmp(block + 433, expected, block[432]);
}

static BOOL waitForChange(struct IOStdReq *io, LONG previous)
{
    int i;
    for (i = 0; i < 10; ++i) {
        LONG count;
        Delay(150);
        count = request(io, TD_CHANGENUM);
        if (count != previous)
            return count == previous + 1;
    }
    return FALSE;
}

static int swap(struct IOStdReq *io)
{
    LONG initial = request(io, TD_CHANGENUM);
    BOOL before, after;
    if (initial < 0 || !checkRoot(io, "FirstOFS") || !waitForChange(io, initial))
        return RETURN_FAIL;
    Printf("empty %ld\n", initial + 1);
    Flush(Output());
    if (!waitForChange(io, initial + 1))
        return RETURN_FAIL;
    Delay(100);
    before = checkRoot(io, "SecondOFS");
    if (request(io, CMD_CLEAR) == -1)
        return RETURN_FAIL;
    after = checkRoot(io, "SecondOFS");
    return before && after ? RETURN_OK : RETURN_ERROR;
}

int main(void)
{
    struct MsgPort *port = CreateMsgPort();
    struct IOStdReq *io;
    int status = RETURN_FAIL;
    if (!port)
        return RETURN_FAIL;
    io = (struct IOStdReq *)CreateIORequest(port, sizeof(struct IOExtTD));
    if (io && !OpenDevice(TD_NAME, 0, (struct IORequest *)io, 0)) {
        status = swap(io);
        CloseDevice((struct IORequest *)io);
    }
    if (io)
        DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(port);
    return status;
}
