# Check

1. `ctest --preset windows-msvc-release -R workspace_selective_merge` prints OK. (Deferred to the final test run.)
2. In the app: make a branch, add a track with notes there, add another track in the main version, then Edit > Merge from branch. No
   question; both tracks are there with their notes and sounds.
3. Add a note to the track in the branch and merge again: the note is in that track.

## Hand trial

2026-12-13, song with BASS (32 notes) and LEAD (24 notes); old program = c812572a5, new = this branch, both run by hand.
BASS and LEAD stay at 32 and 24 notes unless a row says otherwise. STRINGS (8 notes) and ORGAN (6 notes, sound only for listening) are on
the same channel and have one bend each.

| Case | Old | New |
|---|---|---|
| STRINGS here, ORGAN in the other version | one track STRINGS with 14 notes, one question | STRINGS 8, ORGAN 6, no question |
| ORGAN here, STRINGS in the other version | one track ORGAN with 14 notes, one question | ORGAN 6, STRINGS 8, no question |
| STRINGS here, 4 new BASS notes in the other version | refused (`ws.envelope.score`) | BASS 36, STRINGS 8 |
| 4 new BASS notes here, STRINGS in the other version | refused (`ws.envelope.score`) | BASS 36, STRINGS 8 |
| First merge of a branch | STRINGS 14, one question | STRINGS 8, ORGAN 6 |
| One more ORGAN note, second merge | STRINGS 15 | STRINGS 8, ORGAN 7 |
| Back into the branch | STRINGS 15 | ORGAN 7, STRINGS 8 |

In both-added cases each track keeps its bend, its own engine record and its mark; the track of the other version moves from channel 5 to
channel 3, the lowest free one. In the last merge the branch takes over that channel for ORGAN.

Same fingerprint in the old and the new program: the same track in both versions (753bb4d5d175900f), a new track here and a changed note
there (ecda58a5cffd89dd), the other way round (d7da6aaca27fdc1d), new notes in different tracks of both versions (c8cfa7394a4636f6).

Seen on the way, as before this feature: without plans, the engine record of a track that only the other version added does not come
along (rows 4 and 7). Left as it is, because such merges must give the same bytes as before (FR-006).

### Amendment 001: a candidate in parts

Same song; the candidate has a new track ORGAN with 32 notes in 8 bars. STRINGS (8 notes) is the song's own new track. Old program =
c812572a5; with 51e63d1fe the first two rows gave two ORGAN tracks with half of the notes each (second reading).

| Case | Own track | Old | New |
|---|---|---|---|
| Bars 1 to 4, then 5 to 8 | no | ORGAN 32 | ORGAN 32 |
| Bars 1 to 4, then everything | no | ORGAN 32 | ORGAN 32 |
| Bars 1 to 4, then everything of a newer version | no | ORGAN 32 | ORGAN 32 |
| Everything at once | no | ORGAN 32 | ORGAN 32 |
| Each of the four | yes | not accepted (one question), STRINGS 8 | STRINGS 8, ORGAN 32 |

The eight merges of the first table give the same fingerprints as before this amendment.
