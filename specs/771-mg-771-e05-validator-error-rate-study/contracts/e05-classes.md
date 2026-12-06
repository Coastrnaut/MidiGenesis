# Contract: E05 item classes (frozen before the run of record)

Source songs: tests/fixtures/r6/main/songs/main-01..24.mgl. Item i (0..49) of class k (index below) starts at song
(i mod 24) + 1 with rng `random.Random(20261203 + 1000 * (k + 1) + i)`; a rule that does not apply moves to the next
song (wrapping). "pick" means one match chosen by the rng.

Invalid (label invalid; expected reject):

| k | class | edit |
|---|---|---|
| 0 | unknown_keyword | pick one of TEMPO, METER, KEY, COMPOSITION line keywords and append X |
| 1 | bad_note | pick one MOTIF, pick one note, replace its letter with H (a rest becomes H4) |
| 2 | rhythm_count | pick one RHYTHM list and drop its last value |
| 3 | undefined_theme | pick one THEME reference in a TRACK and rename it NO_SUCH_THEME |
| 4 | duplicate_track | pick one TRACK line and repeat it on the next line |
| 5 | bad_meter | METER becomes one of 4/0, 0/4, 4/5 |
| 6 | tempo_range | TEMPO becomes one of 0, 1000, -5 |
| 7 | unbalanced_brace | pick one closing brace and delete it |
| 8 | unknown_engine | pick one ENGINE name and replace it with no_such_engine |
| 9 | bad_register | pick one REGISTER low..high and swap the bounds |
| 10 | bad_key | KEY becomes one of H_MAJOR, C_PURPLE, X |
| 11 | bad_chord | pick the first chord of HARMONY main and replace it with Qmaj9# |

Valid but unusual (label valid; expected accept):

| k | class | edit |
|---|---|---|
| 12 | comments | insert a blank line and a `// a comment line added for E05` line at a picked line after line 2 |
| 13 | whitespace | each "; " becomes ";   " with probability 0.5 |
| 14 | track_order | shuffle the TRACK lines (needs at least 2 tracks and a changed order) |
| 15 | rename_theme | pick one THEME name and rename it everywhere to NAME_R |
| 16 | tempo_edge | TEMPO becomes 40 or 220 |
| 17 | title | COMPOSITION title becomes one of "Ä", "x", or a long title (3 x "A very long title") |

Pass/reject: `studio plan lint --mgl ITEM` exit 0 = passed; 2..10 = rejected; 1 = rejected, internal; other or
timeout = excluded. Patch path (invalid items): `studio plan apply --mgl ITEM --input SONG --replace --dry-run`,
visible = non-zero exit with an envelope error code.
