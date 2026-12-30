# Contract: a start in the package check

Results file, one record per start: `L<TAB><end><TAB><program>[<TAB><argument>…]`, then `E<TAB><message>`. `<end>` is the exit code, the decimal number of a status, or
the starter's words (time limit, file can't be started), on one line without tabs.

| End | FAIL line |
|---|---|
| the expected code | none |
| below 3221225472 | `<command> exited <number>: <message>` |
| 3221225781 | the same, then `[status 0xC0000135: a DLL it needs was not found]` |
| 3221225781, names known | `[status 0xC0000135: a DLL it needs was not found: a.dll, b.dll (needed by c.dll)]` |
| other, 3221225472 and above | the same, then `[status 0x<8 hex digits>]` |

Blanks and line ends at the end of the message are left out before a status. Number of records not as planned: `FAIL: <n> of <m> programs were started`. Exit code of the
check: 1.
