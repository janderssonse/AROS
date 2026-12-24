/* Copyright (C) 2026, The AROS Development Team. All rights reserved. */

#include <proto/dos.h>

/* Execute reports whether the shell ran, not the command's exit status. */
int main(void)
{
    static CONST_STRPTR const commands[] = {"Quit 0", "Quit 5", "Quit 20", NULL};
    BPTR out = Open("NIL:", MODE_NEWFILE);
    int i, rc = RETURN_OK;

    if (!out) {
        return RETURN_FAIL;
    }
    for (i = 0; commands[i]; i++) {
        LONG result = Execute(commands[i], BNULL, out);

        if (result != DOSTRUE) {
            Printf("Execute(%s) returned %ld\n", commands[i], result);
            rc = RETURN_ERROR;
        }
    }
    Close(out);
    return rc;
}
