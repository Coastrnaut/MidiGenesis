# Planted faults

Method: one temporary build of `mg_core_tests` and `midigenesis_ws` held the faults behind the environment variable `MG_PLANT`; each run switched
one on. The faults were never committed. Control run (`MG_PLANT=none`): `backlog.mg_3823.ac01_album_stage_command` and the other album tests pass.

| Fault | Test | Result | Failing line |
|---|---|---|---|
| a field missing from the help (`songs[].declared.title` left out) | `backlog.mg_3823.ac01_album_stage_command` | failed | `help and record agree: songs[].declared.title is not in the help` |
| a holdout path accepted (the check before opening skipped) | `backlog.mg_3823.ac01_album_stage_command` | failed; the other four passed | `project refused, unopened: C:/made-up/out/r6-holdout error: ws.store.open: not a project`; the same for every spelling, the song and the output file |

A first run of the help fault named a field that the record does not have and so removed no line; the test passed, as it should. The run
above removes a real field.
