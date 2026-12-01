# MG-295 actual DAW import: REAPER 7.86 (observed 2026-12-01)

The full record is in `.autonomy/evidence/MG-104/reaper-20261201T2020Z/` (README.md, inputs, reports, comparison.json,
reaper-run.log). The owner approved it in chat on 2026-12-01: "install REAPER".

What REAPER 7.86/x64 (portable, evaluation licence) imported through its Insert Media path:
- production exports from `midigenesis midi-export`:
  - prod-synthwave-default, prod-synthwave-cc-basic and prod-tempo-meter, each with its stems;
  - prod-synthwave-keyswitch-lanes (`keyswitch-basic` plus `tests/fixtures/production/lanes_expression.json`) with
    its 6 stems;
  - prod-jazz-user-map (user articulation map) with its 4 stems.

Observed agreement with the independent reader (`tests/oracles/smf_reader_independent.py`):
- note counts, key ranges, first note positions and channels;
- program changes;
- keyswitch keys, which arrive as notes at key 24;
- controller lanes: CC11 x65, 4 pitch bends and 9 channel-pressure events (78 lane events), plus the cc-basic
  articulation controller;
- tempo and meter, and section markers;
- stems all start at 0.

Observed differences:
- Every stem shows up in REAPER under the song title (from the conductor track), not the stem name.
- Same-key overlapping notes get shortened by REAPER.
- Items end at the last bar with content, not at the song end.

Details and limits are in the MG-104 run README. This is not a listening check. The owner's Ableton Live 12 check
(`daw-import-record.json`) is a separate item and is still pending.

Update (2026-12-01): the owner decided "Fix both, versioned". The version 2 re-import
(`.autonomy/evidence/MG-104/reaper-20261201T2140Z/`) shows stems named after their part and no shortened notes. See
`smf-export-v2.md`.
