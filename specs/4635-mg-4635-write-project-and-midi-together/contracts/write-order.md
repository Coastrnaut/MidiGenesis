# Contract: write order of two-file commands

1. Each command's output set is written in full beside its targets before any rename.
2. Renames follow data-model.md's order, one directly after the other.
3. Every target, and the plan's backup name, is checked before any write; song create checks before the first request.
4. A refusal or a failure while preparing names the file and leaves no new, changed or temporary file.
5. A successful run's bytes and printed lines are unchanged; no new text.
6. `MG_TEST_STOP_AFTER_RENAMES=N` ends the program after N renames; unset, nothing changes.
