# Contract: context inspector (MG-398)

## inspect(song, selection)

| Selection | Kind | Title | Rows (ids) |
|---|---|---|---|
| no tracks, no range, no notes (or only missing notes) | Nothing | "Nothing selected" | - |
| notes (some exist) | Notes | "<n> notes in <t> tracks" | count, tracks, pitch (low-high names), velocity (min-max), start, end, locked, missing |
| range, no existing notes selected | Range | "Bars <a>-<b>" | bars, tracks, sections, notes, locked notes, region locks |
| active track only | Track | "Track <name>" | name, role, channel (1-16), instrument (program + GM name), notes, mute, solo, lock |

Lock lines: "Track <name> is locked", "<k> of <n> notes are locked", "Region lock <id>: <reason>" for region locks
covering the inspected material, "<k> chords locked", "Section <label> is locked" for sections overlapping the range.
canEditNotes = existing notes > 0 and none locked, none on a locked track, none region-locked (reason otherwise).
canEditTrack = an active track exists (Lock/Unlock always offered; rename and instrument refused while locked).

## applyInspectorEdit(song, edit)

| Kind | Effect | Refusals (song unchanged) |
|---|---|---|
| SetVelocity v | every target velocity = v | inspector.range (v outside 1..127), inspector.no_change |
| Transpose d | every target pitch += d | inspector.range (d outside -24..24, d = 0, or result outside 0..127) |
| LockNotes / UnlockNotes | locked flag set / cleared | inspector.no_change (all already in that state) |
| RenameTrack s | MG-438 renameTrack | track.* codes |
| SetInstrument p | MG-438 setTrackInstrument | track.* codes |
| LockTrack / UnlockTrack | track.locked set / cleared | inspector.no_change |

All note kinds: inspector.empty (no targets), inspector.missing (an ID not in the song), and - except Lock/Unlock -
inspector.note_locked, inspector.track_locked; every kind except LockTrack/UnlockTrack: inspector.region_locked when
`regionLockViolations(before, after)` is not empty (reason text names the lock). Labels: "Set velocity of 3 notes to
96", "Transpose 3 notes by +2", "Lock 3 notes", "Rename track to 'Bass 2'", "Set instrument of Bass to 33",
"Lock track Bass".
