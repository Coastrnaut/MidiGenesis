# Data Model: MG-2438 (no product data changes)

| Item | Rule |
|---|---|
| holder command `commit <pitch>` | adds one note of that pitch at tick 0 of track 0 on main, commits as the user, prints `committed <sequence>` |
| stale body | valid `mg.workspace.lock/1` JSON with the live holder's pid and `"state": "released"`, written at offset 0, rest of the old body overwritten with spaces |
| follower oracle | opener's `snapshot("main").revision.sequence` == the sequence the holder printed |
| live-holder oracle | open read-only AND tryUpgrade false AND probe held AND message names the pid AND contains neither "released" nor "free" |
