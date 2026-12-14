# Quickstart: MG-3557

1. `ctest --preset windows-msvc-release -R "workspace_(selective_merge|merge_conflicts)"`: both print OK. (Deferred to the final test
   run.)
2. In the app: make a branch, rename a track there, remove the same track in the main version, then Edit > Merge from branch. There is
   one question for the track. Take incoming: the track is back with all notes.

## Hand trial

Done on 2026-12-13 with a made-up song (bass 32 notes, lead 24 notes) in a new workspace. `midigenesis_ws command` made the versions:
`renamed` (other name and one bend), `edited` (one note changed), `gone` (lead removed), `low` (one bass note changed).

| Merge | Questions before | Questions now | Keep current | Take incoming | Take base |
|---|---|---|---|---|---|
| `gone` into `renamed` | 1 (track) | 1 (track) | 24 notes, 1 bend | no track | 24 notes |
| `renamed` into `gone` | 1 (track) | 1 (track) | no track | 24 notes, 1 bend | 24 notes |
| `gone` into `edited` | 2 (track, note) | 1 (track) | 24 notes | no track | 24 notes |
| `edited` into `gone` | 1 (note only) | 1 (track) | no track | 24 notes | 24 notes |
| `gone` into `moved` | not tried | 1 (track) | 23 notes, 1 bend | no track | 24 notes |
| `moved` into `gone` | not tried | 1 (track) | no track | 23 notes, 1 bend | 24 notes |

`moved` is `renamed` with one lead note moved to the bass; only the helper used it. The bass had 33 notes in every result of `moved` and 32
in all others. The questions were read with `midigenesis_ws merge`. No command can answer them, so a small helper
outside the repository called the same functions as the app for the answers.

Merges without a question (`edited` into `low`, `low` into `renamed`, `gone` into `low`), stored with the program before and after this
feature: the same fingerprint of the song each time.

## Hand trial of amendment 001

Done on 2026-12-13 with the same song and a third track (organ, 24 notes). The program before the amendment is the one of c812572a5.

| Case | Answers | Notes before (bass, lead, organ) | Notes now |
|---|---|---|---|
| A: the note moved to the bass here and to the organ there, lead removed here | track base, note base | 32, 25, 24 (the note twice) | 32, 24, 24 |
| A, other answers | track keep, note base | refused, "track 2 of note 37 is not in the result" | refused, names the note and the track LEAD |
| B: the organ is locked, the other version moved the note there | track base, note keep | 32, 23, 24 (missing) | 32, 24, 24 |
| C: lead renamed and organ removed here; moved to the organ and lead removed there | lead keep, organ take | 32, 23, 25 (missing in the lead) | 32, 24, 25; one new number |
| D: only bar 1 merged; lead removed here, renamed there | track take | 32, 23, 24 (missing) | 32, 23, 25 |
| D: only bar 1 merged; lead removed there | no question | 32, no lead, 24 (missing) | 32, no lead, 25 |
| D: only bar 1 merged; lead removed here, the note only moved there | no question before, now take | 32, no lead, 24 (missing) | 32, 23, 25 |
| E: the note moved into the locked organ, lead removed there | keep | refused, whatever the answer | 32, 24, 24; offered: keep, base |
| E: the lead is locked here and removed there | keep | 32, 24, 24 after 25 questions | 32, 24, 24 after one question |

The table of the first hand trial was repeated: the same numbers. The three merges without a question still have the same fingerprint.

Amendment 002: the lead with a pedal event in a bar whose controllers are locked, removed by the other version: before refused with
`ws.merge.locked`, now one question (keep current, take base); with "keep current" the 24 notes and the pedal stay. All numbers of the
table above were the same again.
