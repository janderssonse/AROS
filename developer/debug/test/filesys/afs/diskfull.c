/* Copyright (C) 2026, The AROS Development Team. All rights reserved. */

#include <aros/debug.h>
#include <proto/dos.h>

/* Supply a disposable DD OFS/FFS volume with 73 or 74 free blocks.
 * The header and 72 data blocks leave room for zero or one extension.
 */
int main(int argc, char **argv)
{
    static UBYTE data[512];
    static struct InfoData info;
    BPTR root, old, file = BNULL, lock;
    LONG size, blocks, i, written;
    SIPTR error;
    int rc = RETURN_FAIL;

    if (argc != 2 || !(root = Lock(argv[1], ACCESS_READ)))
        return RETURN_FAIL;
    old = CurrentDir(root);
    if (!Info(root, &info) ||
        (info.id_DiskType != ID_DOS_DISK && info.id_DiskType != ID_FFS_DISK))
        goto done;
    size = info.id_BytesPerBlock;
    if (size != (info.id_DiskType == ID_DOS_DISK ? 488 : 512))
        goto done;
    blocks = info.id_NumBlocks - info.id_NumBlocksUsed;
    if (blocks != 73 && blocks != 74)
        goto done;
    lock = Lock("__afs_diskfull", ACCESS_READ);
    if (lock) {
        UnLock(lock);
        goto done;
    }
    if (IoErr() != ERROR_OBJECT_NOT_FOUND)
        goto done;
    file = Open("__afs_diskfull", MODE_NEWFILE);
    if (!file)
        goto done;
    for (i = 0; i < 72; i++) {
        if (Write(file, data, size) != size) {
            bug("AFS disk full: failed to write block %ld\n", (long)i);
            rc = RETURN_ERROR;
            goto cleanup;
        }
    }
    written = Write(file, data, 1);
    error = IoErr();
    if (written == -1 && error == ERROR_DISK_FULL) {
        rc = RETURN_OK;
    } else {
        bug("AFS disk full: Write returned %ld, IoErr %ld\n", (long)written, (long)error);
        rc = RETURN_ERROR;
    }
cleanup:
    Close(file);
    if (!DeleteFile("__afs_diskfull")) {
        bug("AFS disk full: could not delete __afs_diskfull\n");
        rc = RETURN_FAIL;
    }
done:
    if (rc == RETURN_FAIL && !file) {
        bug("AFS disk full: supply a private DD OFS/FFS volume with 73 or 74 free blocks\n");
    }
    CurrentDir(old);
    UnLock(root);
    return rc;
}
