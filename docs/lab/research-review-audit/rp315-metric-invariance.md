# RP-315: which metrics stay the same when they should?

2026-12-22, protocol written 21:19 EST, before the first real result. Exploratory: no registered entry, no judgement of any
song, nothing was listened to. The older page is `rp315-metric-stability-and-defect-trace.md`. It left three things open:
bounds fixed before a new run, seven metrics without a fix, and four sentences that E49's parser rejected.

## Protocol

**Question.** We change one property of a finished song. Which of the program's 153 metrics move although they should not?

**Program.** `C:/GIT/MidiGenesis-tmp/check-1996e5c352/bin`: `midigenesis.exe` (sha256 f0e8f64a...) and `midigenesis_ws.exe`
(8a4e9bad...). Metrics are read with `midigenesis_ws studio analyze --input FILE --all --json`, field `raw`.

**Pieces (24).** 20 funk songs, drawn with a fixed seed from the 300 that arrived in one piece and are not in the blind group:
207, 212, 225, 240, 245, 248, 273, 279, 301, 306, 573, 594, 1278, 1565, 1812, 1865, 2046, 2047, 2048, 2154. No song was joined
from pieces. 4 engine songs: `generate --preset` jazz seed 11, classical 12, house 13, folk_waltz 14. A funk song is exported
to MIDI and read back as a project. It then has no chord map, so the metrics that need chords rest on the 4 engine songs.

**Changes.** Each is made on the project file, except the silence, which is made on the MIDI file.

| Change | What is done |
|---|---|
| Transposition | +1 and -5 semitones: notes, key and chords together; drums stay |
| Tempo | every tempo x1.3 |
| Velocity | x0.82, rounded to whole numbers |
| Order of parts | reversed |
| Split | every pitched note becomes two touching halves |
| Merge | two touching notes of one pitch in one part become one; a piece without such notes is no test |
| Silence at the end | the end mark of every MIDI track 4 bars later |
| One bar later (added) | the whole song starts one bar later. Not in the task: two of the seven metrics without a fix fail only here |

**Rules, fixed now.** `rp315-invariance-bounds.tsv` says for each metric and change what may happen: the same value (to 1e-9),
a direction, a factor, a bound, or no claim. For transposition, tempo, velocity, order and one bar later the rules are the
product's own promises (`src/analysis/metric_relations_data.cpp` on origin/main 1ef709cde5). For split, merge and silence there are no
promises, so I wrote them from the formulas. I also claim "the same" under transposition for `melody.late_song_surprise` and
`form.hierarchy_depth`, where the product makes no claim.

**Bounds.** Where rounding must move a value a little, the mean change with its 90% interval must lie inside 0.2 times the spread
between songs (the older page's figures, from 24 other songs). By the ruling of 22 December, a metric without spread or with
fewer than 20 songs gets no bound and reads "not estimable". This hits `groove.accent_agreement` and
`expressive.velocity_contour_correlation`. For these the size is reported.

**Verdicts.** "Breaks": at least one piece breaks the rule. "Holds": none does. "Holds, never moved": the metric had one value
per piece under every change, so the test says little. "Not measured": the program gave no value.

**Controls. If one fails, the run is void.** (1) A project that is only written again must give every value exactly.
(2) Three planted faults must break a rule in every piece: a transposition that forgets one part, a split that loses a quarter
of each note, and an order change that also moves every third note. (3) Everything is run twice and must be equal.

**E49.** The texts of the four rejected sentences were not saved. Today's program is run on the 97 recorded seeds of that arm
(20261203 to 20261299) and on 200 new ones (20261300 to 20261499), twice, with
`studio mgl fuzz --mode uniform --cases 5000 --seed N`. If the grammar has changed, a seed gives other sentences. Then the four
cannot be rebuilt this way, and the page says so.

**Seen before the rules were fixed.** One made-up engine song (progressive_trance, seed 7), a made-up two-part file, and
seed 20261204. None of the songs is in the sample.

**Scripts** (in `C:/GIT/MidiGenesis-tmp/research-r/runs-46/`, first 12 digits of sha256): lib46.py afb2c1ed9157, run46.py
8f92d471f6de, verdict.py 9d4d246a414e, fix46.py f4ed3ca187dd, draw.py c0b64f70349f, fuzz46.py e2bd47b27192, sample.json
b0277ccfd997 (paths and full hashes of the songs), and the rule table beside this page d17e6b368a35.

**Change after the start, 21:22 EST, before any value was read.** The step "one bar later" stopped at the first song, because
controllers are stored as lists and the made-up songs had none. One line of lib46.py was corrected (now e38a86fc9fb0).

**Amendment 1, 21:50 EST, after the verdicts were read and before the count below.** No rule changes. "Merge" turned out to be
almost untested: only 3 of 24 pieces have touching notes, one pair each. Added check, not planned: if merging a split song gives
back the first song note for note, then the split result read backwards is a merge of every pitched note. The check compares
notes only and runs no program. It counts for a piece only if the notes are exactly equal.
