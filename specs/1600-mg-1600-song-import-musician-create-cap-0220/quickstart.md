# Quickstart: note import (MG-1600)

1. `midigenesis mgl import tune.abc --out tune.mgl --project tune.mgproj` writes both files.
2. Change one NOTE line in `tune.mgl` and run `midigenesis mgl compile tune.mgl --out tune.mid`: only that note changes.
3. Set a pitch in a JSON list to 140 and import it: exit code 4 or 5, the message starts with the note's JSON path, and
   no file is written.

Tests: `ctest -R "backlog.cap_0220|cli.mgl_import"` (run deferred to the final test run).
