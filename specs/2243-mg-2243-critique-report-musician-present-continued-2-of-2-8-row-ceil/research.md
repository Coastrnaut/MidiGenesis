# Research: MG-2243

## R1 What "support" is
- Decision: the recorded confidence plus present/cited note counts.
- Rationale: these are the only recorded fields that say how much a finding rests on; MG-472 forbids recomputation.
- Alternatives: the MG-741 support label (supported/contradicted) applies to statements of a critique text, not to measured findings; rejected for this view.

## R2 Which existing work meets AC-2 and AC-4
- AC-2: MG-661 genre review band targets: `actual` against `expected` band, `source` "human reference <key> (<measure>, <locator>); soft reference, not quality" (core.r6_genre_soft_ranges, core.r6_style_bands).
- AC-4: MG-747 `checkCritique`/`markCritique`: contradicted statements marked, not_checkable statements unmarked (cli.r6_critique_check, core.r6_critique_match).
- No evaluate.diagnose change: its output and MCP goldens stay as they are.

## R3 Channel overflow fix
- Decision: insert `CHANNELS REPEAT` as a new line before the first `TRACK` line (MG-3546 statement; the diagnostic's own hint asks for it "above the tracks").
- Rationale: the only edit that keeps every track and its notes; giving tracks explicit shared channels would change sounds.
- Not for MGL JSON: a pointer fix must name an existing member (applyFixJson), and `/channels` is absent when needed.
- Seeds: the MG-735 census already seeds `mgl.arr.too_many_tracks`; it joins the structural list of fixit_seeds.h.

## R4 Whole song
- Decision: no cited notes, song has bars, fromBar 1 and toBar >= the song's last bar (the same length rule as `inSong`).
- Rationale: matches "finding shown as whole song" without guessing from the finding kind.
