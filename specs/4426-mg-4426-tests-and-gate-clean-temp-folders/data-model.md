# Data model: run folders

| Item | Test program | Gate |
|---|---|---|
| Name | `mgt-<6 hex of runner and program>-<process, base 36>[-<n>]` | `mgg-<month day hour minute second>[x...]` |
| Place | the temporary folder the program was started with | the gate's temporary folder |
| Note | `mg-run`: `<runner> <program>`, then the process number | `gate-run`: the gate's run id |
| Held by | the run and test programs it started | the gate, or the running workflow step |

States: made and held → removed by its owner (end) or left (killed) → removed by a later run of the same owner kind when the
note is free (gate: and an hour old).

Variables: `TEMP`, `TMP`, `TMPDIR` = the run folder; `MG_TEST_TEMP_ROOT` = the run folder of the outermost test program.
