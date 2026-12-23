# Contract: run folders

| Situation | Result |
|---|---|
| Test program returns or calls the normal exit, any result | its run folder is gone |
| `MG_KEEP_TEMP=1` | the folder stays; error output has `MG_KEEP_TEMP=1: kept <path>`; no left-over is removed |
| Killed, crashed | the folder stays until the next start of the same program |
| Note held by anybody | never removed by another run |
| No note, a note of another program, another name | never removed by a test program |
| Gate passes | its folder is gone; output has `[gate] run temp folder removed` |
| Gate fails | its folder stays; output has `[gate] run temp folder kept: <path>` |
| Gate starts | earlier gate folders that are free and an hour old go; `MG_GATE_PRUNE_TEMP=0` and `-DGATE_PRUNE_TEMP=OFF` switch this off |
| Entry older than 24 hours with a `.git` or a protected name | stays |
| Entry with a protected name inside a folder that goes | stays unopened; the rest goes; the output says how many stay |
| Build and other steps of a gate | keep the shared temporary folder |

A removal that fails prints a warning and changes no result. `--list` and `--planted-marker` make no folder.
