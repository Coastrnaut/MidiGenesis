# RP-315: which metrics stay the same when they should?

2026-12-22, protocol written 21:19 EST, before the first real result. Exploratory: no registered entry, no judgement of any
song, nothing was listened to. The older page is `rp315-metric-stability-and-defect-trace.md`. It left three things open:
bounds fixed before a new run, seven metrics without a fix, and four sentences that E49's parser rejected.

## Protocol

**Question.** We change one property of a finished song. Which of the program's 153 metrics move although they should not?

**Program.** `C:/GIT/MidiGenesis-tmp/check-1996e5c352/bin`: `midigenesis.exe` (sha256 f0e8f64a...) and `midigenesis_ws.exe`
(8a4e9bad...). Metrics are read with `midigenesis_ws studio analyze --input FILE --all --json`, field `raw`.

**Pieces (24).** 20 funk songs, drawn with a fixed seed from the 300 that arrived in one piece and are not in the blind group:
208, 213, 226, 241, 246, 249, 274, 280, 302, 307, 573, 594, 1278, 1565, 1812, 1865, 2046, 2047, 2048, 2154. No song was joined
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

## Results (written 21:55 EST)

**In short.** Of the 153 metrics, 6 break a rule that says "the same", and one more breaks two promised directions. Three of the six
are the bar-shift faults already known, one is already in the ledger, and two are new: they appear when silence is added at the end.

**Controls: all passed.** Writing a project again changed 0 of 153 values in 24 pieces. Each planted fault broke rules in 24 of 24
pieces (at least 22, 13 and 62 rules). Both passes gave the same 360 results and 68 song files, byte for byte.

| Change | Holds | of these never moved | Inside the bound | Breaks | Not estimable | Not measured | No claim |
|---|---|---|---|---|---|---|---|
| Transposition +1 / -5 | 145 / 145 | 14 / 14 | - | 0 / 0 | - | - | 8 / 8 |
| Tempo x1.3 | 146 | 14 | - | 1 | - | - | 6 |
| Velocity x0.82 | 142 | 15 | 4 | 0 | 2 | - | 5 |
| Parts reversed | 145 | 15 | 6 | 1 | - | - | 1 |
| Split | 41 | 11 | - | 0 | - | - | 112 |
| Merge (3 pieces, one pair each) | 38 | 11 | - | 0 | - | - | 115 |
| Silence at the end | 124 | 4 | - | 2 | - | 21 | 6 |
| One bar later (added) | 125 | 12 | - | 4 | - | - | 24 |

The verdict for every metric is `C:/GIT/MidiGenesis-tmp/research-r/runs-46/out1.tsv` (not in git); the rule table is beside this page.
"Holds" with 24 pieces still allows a fault in up to 14% of pieces like these (exact 95% interval). With 4 pieces it is up to 60%.

### What breaks

| Metric | Change | Pieces (95% interval) | Mean / largest change | Cause (read in the code) | Owner on main |
|---|---|---|---|---|---|
| `melody.phrase_development` and `_v2` | one bar later | 19 of 23 (61-95%) | -0.082 / -0.667 | two-bar groups are counted from bar 1 of the file, `analysis.cpp:387` | none |
| `seam.density_step` | one bar later | 24 of 24 (86-100%) | +0.096 / +0.262 | the start of the first section counts as a boundary, `metric_seam.cpp:136` | none; MG-2711 extends this family but does not ask for it |
| `voice.parallel_perfect_rate_v2` | parts reversed | 10 of 24 (22-63%) | -0.019 / -0.179 | the interval is taken from the first part to the second; a fourth and a fifth swap, `metric_versioned.cpp:116` | MG-4178, pending |
| `tension.resolution_lag` | silence | 6 of 24 (10-47%) | +0.134 / +0.8 bars | an unresolved lag runs to the end of the section, and the silence makes the last section longer, `metric_tension.cpp:180` | none |
| `rhythm.groove_consistency` | silence | 4 of 24 (5-37%) | -0.002 / -0.025 | the last played bar is compared with the empty bar after it, `analysis.cpp:441` | none |
| `audio.transient_density` | tempo x1.3 | 13 of 24 (33-74%) | -0.018 / -0.329 | the promise "rises" is wrong. Probably close notes stop counting: two must be 5 windows of 10 ms apart | none |
| `audio.transient_density` | one bar later | 8 of 24 (16-55%) | -0.019 / -0.147 | the promise "falls" is wrong in single songs; cause not looked for | none |

- `_v2` of phrase development equals the old value in all 24 pieces, so the new version does not cure the fault.
- `groove_consistency` breaks only in the engine songs. The three funk songs I looked at already end with one or two empty bars.
- "None" means: no entry in main's ledger (1ef709cde5) names the metric together with this fault. Other wording could be missed.

### Silence at the end changes six more metrics by their formula

No rule was broken here, because the formula divides by the length of the song or of its last section. All 24 pieces moved. Pieces
that moved by more than 0.2 times the spread between songs: `rhythm.density_consistency` 24 (mean -0.089),
`arrangement.section_contrast` 10, `longform.form_balance` 6, `longform.transition_smoothness` 3, `arrangement.polyphony` 3,
`song.section_contrast` 2. A person who only moves the end mark of a file would not expect that.

### The seven metrics without a fix

| Metric | Now |
|---|---|
| `rhythm.metric_accent_alignment`, `expressive.accent_consistency` | inside the bound; no piece over it. Rounding does no harm here |
| `expression.dynamic_arc_fit` | inside the bound, but the 20 funk songs all read the stand-in value 0.5 (MG-3962), so this rests on 4 songs: **not shown** |
| `groove.accent_agreement` | not estimable. 1 of 24 pieces moves by more than the product's own 0.02 (0.044) |
| `expressive.velocity_contour_correlation` | not estimable. 4 of 24 pieces move by more than 0.02; largest 0.434 to 0.596 (song 213) |
| `melody.phrase_development`, `seam.density_step` | still broken, see above |

So the product's fixed 0.02 is not true for two metrics. `expression.velocity_arc` (the sixth with that promise) is inside its bound.
`longform.energy_arc_fit` also reads 0.5 in every funk song; its "holds" rests on 4 songs.

### Split, merge, and two open doubts

- **Split:** all 41 metrics that should not care do not. 99 of the other 112 move, 40 of 78 with a bound by more than it on
  average. Largest against its bound: `groove.timing_deviation`, +7.25 ms. This is expected, not a fault.
- **Merge:** the direct test says almost nothing (3 pieces, one pair of notes each). By amendment 1 the split result can be read
  backwards for the 20 funk songs, where merging gave back every note. There 26 of the 38 metrics have a value, and all 26 hold. In the 4 engine songs it did
  not, because notes of one pitch overlap.
- **Transposition:** `form.hierarchy_depth` (24 pieces) and `melody.late_song_surprise` (15 pieces) stay the same. The product lists
  both as doubtful; it could now promise "unchanged".

### E49: the four sentences

"The four E49 sentences" can mean the four generated MGL sentences or the sentences of the papers about them. Both are covered.

- The four texts **cannot be rebuilt** with today's program: the grammar has grown, and 0 of 97 seeds give the recorded report. The
  recorded build was not run.
- **The fault is still there.** Today's program rejects 4 sentences that its own grammar allows: seeds 20261264 (case 59), 20261275
  (172), 20261435 (156) and 20261468 (235). That is 2 in 27,984 cases on the 97 recorded seeds and 2 in 56,384 on 200 new ones.
  Both passes are equal. Whether the cause is the old one is unknown.
- **Why nobody can see the text:** the program knows the error code and the first 160 characters (`grammar_fuzz.cpp:827`), but the
  command prints only kind, stage and case number (`studio_mgl.cpp:210-214`). Printing them is the first step to a fix.
- No ledger entry owns the rejection or the missing text. MG-805 and MG-3418 ask for the experiment, not for a fix.

Repeat: `midigenesis_ws studio mgl fuzz --mode uniform --cases 5000 --seed 20261264 --json`

**Paper text (applied 2026-12-22 by the research lead).** The recorded outcome of E49 stays. The third row was **not** applied: that sentence states a consequence fixed before the runs.

| Place | Old | New |
|---|---|---|
| manuscript.md:161 | The parser rejected 4 generated sentences that the grammar allows (E49). | The parser rejected 4 generated sentences that the grammar allows (E49); an exploratory rerun on a build of 22 December 2026 again found 4, in 84,368 cases. |
| manuscript.md:1101 | the tool does not shrink failing inputs; | the tool does not shrink failing inputs and did not save the four texts, so their cause is unknown; |
| manuscript.md:1112 | E49: reason C01-R2 is narrowed until the parser is fixed and measured again under a new entry. | E49: reason C01-R2 is narrowed until grammar and parser agree and this is measured again under a new entry. |
| technical-report.md:1535 | 0 crashes or timeouts; 4 grammar sentences rejected by the parser | 0 crashes or timeouts; 4 grammar sentences rejected by the parser (texts not saved, cause unknown) |

### For engineering (proposals, no ids given)

1. `melody.phrase_development` and `_v2`: count phrases from the first note or section. `seam.density_step`: skip the start of the
   first section. `tension.resolution_lag`, `rhythm.groove_consistency`: stop at the last sounding bar. New metric versions only.
2. `metric_relations_data.cpp`: correct the promises for the two bar-shift metrics, for `audio.transient_density` (tempo, bar
   shift) and the fixed 0.02 for the two velocity metrics.
3. `studio mgl fuzz`: print the code, the name and the text of each finding. Then fix the four sentences.

### Repeated by the research lead

At 21:57 EST, with another method: the MIDI files of song 1278 and of three engine songs (jazz 11, house 13, folk_waltz 14) were
changed directly and read again. A file that was only rewritten gave all 153 values exactly. One bar later moved
`melody.phrase_development`, `_v2` and `seam.density_step` in all four; silence moved `tension.resolution_lag` in two and
`rhythm.groove_consistency` in three. The four E49 seeds gave the same four rejections. Song numbers of lanes f200 and f300 were
one too low in the first version and are corrected (200 or 300 + cell).

### Text for the deviation entry (for the engineering lead, when MG-4232 is built)

The lead fills in the number, the date, the commit and the two hashes. `[...]` marks these places.

> [NN]. **[date], E41 (R6-138): a corrected table of metric promises beside the frozen one (MG-4232).** Found after the run of
> record, on the exploratory build 1996e5c352. No recorded result, outcome or claim changes.
>    - *What was wrong.* The frozen table (`src/analysis/metric_relations_data.cpp`, sha256 [old]) states what each metric does
>      when a song is changed. Four of its statements have a counterexample:
>      `audio.transient_density` should rise at 1.3 times the tempo, but falls from 1.502 to 1.395 (house, seed 13);
>      it should fall when the song starts one bar later, but rises from 1.502 to 1.525 (the same song);
>      `groove.accent_agreement` should stay within 0.02 when all velocities are multiplied by 0.82, but moves from -0.192 to -0.148
>      (folk_waltz, seed 14);
>      `expressive.velocity_contour_correlation` should do the same, but moves from 0.434 to 0.596 (funk song 213).
>    - *How often.* In 24 pieces (20 funk songs, 4 engine songs) the four statements fail in 13, 8, 1 and 4 pieces.
>    - *What changes.* A new version of the table (sha256 [new], commit [sha]) marks these four statements as "undeclared" and gives
>      the counterexample as the reason. All other statements, and all metrics, stay as they are.
>    - *What stays.* The frozen table keeps its text and its hash. E41 is not run or judged again: its recorded result still reads
>      the frozen table. E41 had already reported the two velocity cases among its eight violating pairs; the two cases of
>      `audio.transient_density` are not among them.
>    - *Limit.* The counterexamples are exploratory. They show that the four statements are not always true, not how often they
>      fail in other music. The cause was not proven.
>    - *Source.* `docs/lab/research-review-audit/rp315-metric-invariance.md` on research/paper; lead record, append-only.

### Not checked

- 21 metrics have no value on a MIDI file without a chord map, so silence was not tested for them. 15 metrics never moved in any
  test, planted ones included; for them "holds" says little.
- Chord metrics rest on 4 engine songs, and `song.hook_recurrence` and `song.hook_distinctiveness` on 1.
- One amount per change (two for transposition). Drums were not split or merged. Sections were not reordered.
- The bounds come from 24 older songs of another style. They are fixed before this run, but their factor 0.2 is still a convention.
- Causes are read in the code. No fix was tried. This is exploratory and changes no registered outcome.

**RP-315:** bounds were fixed before a run, and each E41 metric fault is traced to a cause. Not met: five of the seven metrics are
unproven or broken, four of them with no owner, and E49 has no fix. My proposal is to keep it open until those have ids.
