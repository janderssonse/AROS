/*
    Copyright (C) 1995-2026, The AROS Development Team. All rights reserved.

    Desc: Execute a CLI command
*/

#include <aros/debug.h>
#include <dos/dosextens.h>
#include <utility/tagitem.h>

#include "dos_intern.h"

/*****************************************************************************

    NAME */
#include <proto/dos.h>

        AROS_LH3(LONG, Execute,

/*  SYNOPSIS */
        AROS_LHA(CONST_STRPTR, string, D1),
        AROS_LHA(BPTR  , input , D2),
        AROS_LHA(BPTR  , output, D3),

/*  LOCATION */
        struct DosLibrary *, DOSBase, 37, Dos)

/*  FUNCTION
        Execute a CLI command specified in 'string'. This string may contain
        features you may use on the shell commandline like redirection using >,
        < or >>. Execute() doesn't return until the command(s) that should be
        executed are finished.

        If 'input' is not NULL, more commands will be read from this stream
        until end of file is reached. 'output' will be used as the output stream
        of the commands (if output is not redirected). If 'output' is NULL the
        current window is used for output -- note that programs run from the
        Workbench doesn't normally have a current window.

    INPUTS
        string - pointer to a NULL-terminated string with commands
                 (may be NULL)
        input  - stream to use as input (may be NULL)
        output - stream to use as output (may be NULL)

    RESULT
        DOSTRUE if the shell was started, DOSFALSE otherwise. This is
        independent of the return code of the command(s).

    NOTES

    EXAMPLE

    BUGS

    SEE ALSO

    SystemTagList()

    INTERNALS
        SystemTagList() supplies the CLI number only after successful
        initialization. The command's own return code may be -1.

*****************************************************************************/
{
    AROS_LIBFUNC_INIT

    LONG cliNum = -1;
    struct TagItem tags[] =
    {
        { SYS_Background, TRUE         },
        { SYS_Asynch,     FALSE        },
        { SYS_Input,      (IPTR)input  },
        { SYS_Output,     (IPTR)output },
        { SYS_Error,      (IPTR)NULL   },
        { SYS_CliNumPtr,  (IPTR)&cliNum },
        { TAG_DONE,       0            }
    };

    D(bug("[Execute] input = %p, output = %p, cmd = \"%s\"\n", input, output, string));

    /* Keep reading an interactive input after the initial command finishes.
     * Workbench 1.3's CLI launcher passes its Shell-Startup command here.
     */
    if (input != BNULL && IsInteractive(input) && output == BNULL)
        tags[0].ti_Data = FALSE;

    if ((!string || string[0] == 0) && input == BNULL && output == BNULL)
        string = "Run NewShell";

    /* A command can itself return -1. A BCPL shell can have CLI number 0. */
    SystemTagList(string, tags);

    return cliNum != -1 ? DOSTRUE : DOSFALSE;

    AROS_LIBFUNC_EXIT
} /* Execute */

