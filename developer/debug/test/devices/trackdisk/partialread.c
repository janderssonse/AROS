/* Copyright (C) 2026, The AROS Development Team. All rights reserved.
 *
 * DESTRUCTIVE: run partialread WRITE-BLANK-DF0 only on a disposable,
 * zero-filled DD or HD image. Writes the last sector of track 2.
 */
#include <devices/trackdisk.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <string.h>

static UBYTE data[3 * 512], expected[3 * 512];

static BOOL transfer(struct IOStdReq *io, UWORD cmd, ULONG offset, ULONG length, APTR buffer)
{
    io->io_Command = cmd;
    io->io_Offset = offset;
    io->io_Length = length;
    io->io_Data = buffer;
    if (DoIO((struct IORequest *)io) ||
        ((cmd == CMD_READ || cmd == CMD_WRITE) && io->io_Actual != length))
    {
        Printf("Command %ld: error %ld, actual %ld\n",
               (LONG)cmd, (LONG)io->io_Error, io->io_Actual);
        return FALSE;
    }
    return TRUE;
}

static int partialRead(struct IOStdReq *io)
{
    struct DriveGeometry geo;
    ULONG offset;

    if (!transfer(io, TD_GETGEOMETRY, 0, sizeof(geo), &geo) ||
        (geo.dg_TrackSectors != 11 && geo.dg_TrackSectors != 22))
        return RETURN_FAIL;
    offset = (3 * geo.dg_TrackSectors - 2) * 512;
    if (!transfer(io, CMD_READ, 0, 512, data) || memcmp(data, expected, 512) ||
        !transfer(io, CMD_READ, offset, sizeof(data), data) ||
        memcmp(data, expected, sizeof(data)))
        return RETURN_FAIL;

    /* Start with only one buffered sector. Read it alone, then with both
     * neighbours, crossing the track boundary. */
    memset(expected + 512, 0x5a, 512);
    if (!transfer(io, CMD_CLEAR, 0, 0, NULL) ||
        !transfer(io, CMD_WRITE, offset + 512, 512, expected + 512) ||
        !transfer(io, CMD_READ, offset + 512, 512, data) ||
        memcmp(data, expected + 512, 512))
        return RETURN_FAIL;
    if (!transfer(io, CMD_READ, offset, sizeof(data), data) ||
        memcmp(data, expected, sizeof(data)))
    {
        PutStr("Partial track read failed\n");
        return RETURN_ERROR;
    }
    return RETURN_OK;
}

int main(int argc, char **argv)
{
    struct MsgPort *port;
    struct IOStdReq *io;
    int rc = RETURN_FAIL;

    if (argc != 2 || strcmp(argv[1], "WRITE-BLANK-DF0") || !Inhibit("DF0:", DOSTRUE))
        return RETURN_FAIL;
    port = CreateMsgPort();
    if (port)
    {
        io = CreateIORequest(port, sizeof(struct IOExtTD));
        if (io)
        {
            if (!OpenDevice(TD_NAME, 0, (struct IORequest *)io, 0))
            {
                rc = partialRead(io);
                transfer(io, TD_MOTOR, 0, 0, NULL);
                CloseDevice((struct IORequest *)io);
            }
            DeleteIORequest((struct IORequest *)io);
        }
        DeleteMsgPort(port);
    }
    if (!Inhibit("DF0:", DOSFALSE))
        return RETURN_FAIL;
    return rc;
}
