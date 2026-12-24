/* Copyright (C) 2026, The AROS Development Team. All rights reserved.
 *
 * Run from the directory containing systemstack. The child checks the
 * command stack directly, without parsing localized Stack output.
 */
#include <dos/dostags.h>
#include <proto/dos.h>
#include <string.h>

int main(int argc, char **argv)
{
    struct CommandLineInterface *cli = Cli();
    LONG saved, rc;

    if (!cli || argc > 2)
        return RETURN_FAIL;
    if (argc == 2) {
        LONG expected;
        LONG actual = cli->cli_DefaultStack * CLI_DEFAULTSTACK_UNIT;

        if (!strcmp(argv[1], "inherit"))
            expected = 40000;
        else if (!strcmp(argv[1], "explicit"))
            expected = 24000;
        else
            return RETURN_FAIL;
        if (actual == expected)
            return RETURN_OK;
        Printf("Expected %ld bytes, got %ld\n", expected, actual);
        return RETURN_ERROR;
    }

    saved = cli->cli_DefaultStack;
    cli->cli_DefaultStack = 40000 / CLI_DEFAULTSTACK_UNIT;
    rc = SystemTags("systemstack inherit", TAG_DONE);
    if (rc == RETURN_OK)
        rc = SystemTags("systemstack explicit", NP_StackSize, 24000, TAG_DONE);
    cli->cli_DefaultStack = saved;
    return rc == RETURN_OK ? RETURN_OK : RETURN_ERROR;
}
