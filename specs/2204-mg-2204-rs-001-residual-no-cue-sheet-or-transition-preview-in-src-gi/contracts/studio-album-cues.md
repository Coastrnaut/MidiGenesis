# Contract: studio album cue-sheet and studio album transition

## studio album cue-sheet
`midigenesis_ws studio album cue-sheet --project DIR --out OUT [--gap S | --gaps S1,S2,...] [--album TOKEN] [--overwrite] --json`
- Writes `album.cues.json`, `album.cues.csv`, `album.cues.manifest.json` in OUT.
- Result: `{"outcome": "exported", "album", "cue_sheet": <mg.album.cue_sheet/1>, "files", "manifest", "engine_version", "written"}`.
- Refusals: `ws.album.none` (7), `ws.album.token` (2), `ws.album.cue_track` (5), `studio.usage.gap` (2: bad number, out of range, list
  length not tracks-1, both options), `studio.usage.out` (2), `studio.output.exists` (7), `studio.output.inside_project` (7).

## studio album transition
`midigenesis_ws studio album transition --project DIR --from N --out OUT [--tail S] [--head S] [--gap S] [--wav] [--album TOKEN] [--overwrite] --json`
- Writes `transition-NN-MM.mid` (NN = N, MM = N+1, two digits), `transition-NN-MM.json`, with `--wav` also `transition-NN-MM.wav`, and
  `transition-NN-MM.manifest.json`.
- Result: `{"outcome": "exported", "album", "transition": <mg.album.transition/1>, "files", "manifest", "engine_version", "written"}`.
- Refusals: `studio.usage.from` (2), `studio.usage.window` (2: tail/head not in (0, 600]), `studio.usage.gap` (2), `ws.album.cue_track`
  (5), and the output and album refusals above.

Both are read-only toward the workspace, offline, deterministic, and listed in the studio catalogue.
- The transition preview leaves out muted tracks: it plays what the song plays. Tracks with no note in their window are left out too.
