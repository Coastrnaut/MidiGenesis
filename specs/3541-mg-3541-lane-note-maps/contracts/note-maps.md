# Contract: maps, ranges and key switches on export

- `note_map`: applied to every note of the lane; an entry with `word` counts only for parts whose name holds the word and comes first, so muted
  notes may have keys of their own. Report: `lane 1 "Kick" mapped=128`. Where the map puts two keys of one part on
  one key, a later note ends the earlier one: `lane 1 "Kick": 3 notes end early, because the note map puts another key of the same part on the same key`.
- `range`: report `lane 9 "Picked bass" out_of_range=3 lowest=C1 allowed=D1-G4`. The notes are written.
- `key_switches`: the switch is played a 32nd note before the note, not before the song's start, for a 32nd note, at loudness 100. Notes without a switch of their own after another switch are reported. Report:
  `lane 12 "Guitar left chug" key_switches=14`.
- The report file has the fields `mapped`, `allowed`, `out_of_range`, `lowest`, `highest` and `key_switches` per lane, only when the lane has the setting.
