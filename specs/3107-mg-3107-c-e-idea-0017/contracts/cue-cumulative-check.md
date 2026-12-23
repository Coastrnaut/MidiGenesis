# Contract: cli.studio.album_cue_cumulative (MG-3107)

Command run by the test, existing interface only (MG-2204):
- `studio album cue-sheet --out DIR --gap 0`
- `studio album transition --from 1 --out DIR --wav` and `--from 2`
- `studio album transition --from 3` is refused (studio.usage.from).

Pass line: `album_g146_check: OK cues`. Fails when any validator rule in data-model.md is not met, or when any planted run
(start shifted by 1 ms, rows swapped, one preview missing) is accepted.
