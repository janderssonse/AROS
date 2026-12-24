/*
    Copyright (C) 2026, The AROS Development Team. All rights reserved.

    Run only in a small disposable Amiga guest. Keep the original text
    in a block too large to duplicate. A short string must still fit.
*/
#include <exec/memory.h>
#include <dos/dos.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    Object *obj;
    STRPTR text, copy;
    ULONG size;
    int rc = RETURN_FAIL;

    if (argc != 2 || strcmp(argv[1], "SMALL-GUEST"))
        return RETURN_FAIL;
    obj = TextObject, MUIA_Text_Contents, (IPTR)"warmup", End;
    if (!obj)
        return RETURN_FAIL;
    MUI_DisposeObject(obj);

    size = AvailMem(MEMF_LARGEST);
    if (size < 512 * 1024 || size > 16 * 1024 * 1024)
        return RETURN_FAIL;
    size -= size / 4;
    text = AllocVec(size, MEMF_ANY);
    if (!text)
        return RETURN_FAIL;
    memset(text, 'x', size - 1);
    text[size - 1] = 0;
    if (AvailMem(MEMF_LARGEST) >= size)
        goto done;
    obj = TextObject, MUIA_Text_Contents, (IPTR)"short", End;
    if (!obj)
        goto done;
    copy = (STRPTR)XGET(obj, MUIA_Text_Contents);
    if (!copy || strcmp(copy, "short"))
    {
        MUI_DisposeObject(obj);
        goto done;
    }
    MUI_DisposeObject(obj);
    obj = TextObject, MUIA_Text_Contents, (IPTR)text, End;
    if (obj)
    {
        copy = (STRPTR)XGET(obj, MUIA_Text_Contents);
        printf("Expected failure for %lu bytes, got %lu characters\n",
               (unsigned long)size, copy ? (unsigned long)strlen(copy) : 0UL);
        MUI_DisposeObject(obj);
        rc = RETURN_ERROR;
    }
    else
        rc = RETURN_OK;
done:
    FreeVec(text);
    return rc;
}
