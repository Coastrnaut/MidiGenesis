# How the marks on E64's 39 metrics can be lifted (draft, nothing registered)

Group R98, 2026-12-23. This page holds a draft entry. It registers and freezes nothing and lifts no mark. The owner decides on both.
"Ran" = computed or run by this group. "Read" = taken from a file. "Inferred" = concluded, not tested.

## Plan (written before the numbers below)

**Known before the plan (read).** `e64-cause-check.md` (22 December) used all 24 songs: with the track roles kept in the file, none of the
39 metrics moved in 22 songs, and moves remained in main-13 and main-15. Two things stayed open there: the overlap explanation for those two
songs was not tested, and the causes were not given per metric.

1. **Per metric:** from the recorded E64 cells and analyses: which crossing, which songs, the size of the largest move.
2. **Small run**, build 751711186f, at most 3 songs per question, before 08:50, one process at a time:
   - Q1: do the exported notes differ from the plan's notes? (pitch, start, length, velocity, track)
   - Q2: do the moves stop when roles are kept (`--song-marks`)?
   - Q3: in main-13 and main-15, do the remaining moves stop when overlapping notes of one pitch are removed from the plan first?
   - Q4: does the program say that it guessed the melody track when the file has no roles?
3. **Sorting rule, fixed now.** For each metric and each song in which it moved:
   - (a) the control changed something that the metric reads, and the move stops when only that is restored;
   - (b) the move stays although everything the metric reads was restored, or the metric gives a number from a substitute input without
     saying so;
   - (c) the input that changed is one the metric should read, but its card does not name it.
   One metric can have more than one kind. Then all are printed; none is dropped to make the table simpler.
4. **Attack:** three metrics placed in (a) are argued into (b), with the strongest case that the source allows.
5. **Tolerances** in the draft come from number formats and the time grid of a MIDI file, never from the sizes in step 1.

## Result in short (runs of 2026-12-23, 08:10 to 08:22 EST)

- **The causes now account for every move in the four songs tried (ran).** A plain MIDI file loses the part roles, loses the theme tags on
  the notes, and shortens a note when the same pitch starts again on the same track. With all three applied to the plan, its values equal
  the file's values exactly for all 39 metrics. The songs are main-09, main-13, main-15 and main-24.
- **Role marks alone are not enough (ran).** The check of 22 December worked because every moved song has a lead part. With the lead roles
  taken out of main-24 and main-09, so that only theme tags show the melody, 19 and 21 of the 39 still move with `--song-marks`. With `--plan-marks` added, none of all 153
  metrics moves, including those that E64 set apart as format loss.
- **The studio route has no `--plan-marks` (ran: refused as unknown option).** MG-3923 adds it to `--song-marks`. It is built on a branch
  and is not in the build used here (read).
- **An easy repeat would pass without testing anything (ran).** In 3 songs from the offline generator, with a lead sound that a plain
  import misreads, 0 of the 39 were at risk: the import falls back to the highest track, and that was the lead anyway. With two leads,
  20 to 22 were at risk. The draft therefore counts a pass only for songs in which the plain file does move the metric.
- **No mark is lifted here.**

## 1 and 2. The 39 metrics

**Which control (read from the recorded cells).** All 206 moves belong to the first export, plan to MIDI. A second save of the MIDI file
and a save of the project moved none. The second save compares equal files, so it could not have failed (`checks-that-cannot-fail.md`, F6).

**Kinds.** (a), (b) and (c) follow the sorting rule in the plan. In all 39 the control changed something the metric reads, so E64's own
statement that the round trip "changes no musical content" was wrong. For the first table no note changed; what changed is the
information which part is the melody. For the second table notes really became shorter.

**Table 1: 23 metrics that read the melody.** Cause: roles, and theme tags where no lead part is left. Kind (a) was run for each metric in
at least one of the four songs; for the other songs it is inferred from the check of 22 December.

| Metric | Songs | Largest move | In | Kinds |
|---|---|---|---|---|
| `development.motif_edit_distance` | 8 | 0.8194, moved by 0.62 | main-09 | a, b, c |
| `development.novelty_ratio` | 9 | 0.2428, moved by 0.69 | main-04 | a, b, c |
| `development.repetition_balance` | 9 | 0.6540, moved by 0.65 | main-08 | a, b, c |
| `development.thematic_return_timing` | 4 | 0.2946, moved by 0.24 | main-09 | a, b, c |
| `development.transformation_diversity` | 6 | 0.2857, moved by 0.29 | main-05 | a, b, c |
| `expressive.phrase_end_lengthening` | 8 | 0.8127, moved by 0.56 | main-09 | a, b, c |
| `expressive.velocity_contour_correlation` | 8 | 0.8218, moved by 0.26 | main-05 | a, b, c |
| `form.phrase_length_entropy` | 2 | 0.5548, moved by 0.027 | main-05 | a, b, c |
| `interval.contour_reversal_rate` | 9 | 0.3608, moved by 0.46 | main-02 | a, b |
| `interval.gap_fill` | 8 | 0.0556, moved by 0.72 | main-02 | a, b |
| `interval.leap_ratio` | 9 | 0.0000, moved by 0.37 | main-15 | a, b |
| `interval.longest_repeat` | 9 | 1.0000, moved by 0.89 | main-15 | a, b |
| `interval.mean_abs` | 9 | 0.1630, moved by 0.25 | main-15 | a, b |
| `interval.transition_entropy` | 9 | 0.0783, moved by 0.18 | main-15 | a, b |
| `melody.contour_variety` | 9 | 0.1840, moved by 0.53 | main-02 | a, c |
| `melody.interval_entropy` | 9 | 0.6978, moved by 0.42 | main-09 | a, c |
| `melody.leap_recovery` | 7 | 1.0000, moved by 0.98 | main-15 | a, c |
| `melody.motif_recurrence` | 9 | 0.7951, moved by 0.67 | main-04 | a, c |
| `melody.phrase_development` | 8 | 0.2174, moved by 0.78 | main-09 | a, c |
| `melody.pitch_entropy` | 9 | 0.7595, moved by 0.34 | main-09 | a, c |
| `melody.range_usage` | 9 | 1.0000, moved by 0.5 | main-04 | a, c |
| `melody.stepwise_ratio` | 9 | 0.4211, moved by 0.4 | main-15 | a |
| `song.melody_in_scale_time` | 1 | 0.9405, moved by 0.06 | main-24 | a |

**Table 2: 16 metrics that read note lengths.** They moved only in main-13 and main-15, where a PAD note is still sounding when the same
pitch starts again. Kind (a) was run for 15. For `audio.peak_dbfs` it is inferred: it did not move in this build, whose PAD parts have 3
and 2 such overlaps; E64's files show 5 and 11.

| Metric | Songs | Largest move | In | Kinds |
|---|---|---|---|---|
| `arrangement.polyphony` | 2 | 0.6172, moved by 0.017 | main-15 | a, b |
| `audio.crest_factor_db` | 2 | 0.6880, moved by 8.3e-05 | main-15 | a |
| `audio.peak_dbfs` | 1 | 0.9049, moved by 0.0012 | main-15 | a |
| `audio.rms_dbfs` | 2 | 0.6338, moved by 2.8e-05 | main-15 | a |
| `audio.spectral_centroid_hz` | 2 | 0.1074, moved by 0.0012 | main-15 | a |
| `expression.articulation_variety` | 1 | 0.5478, moved by 0.068 | main-13 | a |
| `expressive.articulation_ratio` | 2 | 0.7715, moved by 3.2e-05 | main-15 | a |
| `harmony.dissonance_rate` | 1 | 0.0711, moved by 0.0022 | main-13 | a |
| `pitch.class_entropy_weighted` | 2 | 0.6919, moved by 0.0079 | main-15 | a |
| `rhythm.duration_entropy` | 2 | 0.2560, moved by 0.0083 | main-15 | a |
| `tension.centroid_motion` | 2 | 0.2217, moved by 0.0041 | main-13 | a |
| `tension.key_distance` | 2 | 0.1590, moved by 0.0079 | main-15 | a |
| `tension.pc_dispersion` | 2 | 0.3265, moved by 0.0052 | main-15 | a |
| `texture.polyphony_mean` | 2 | 0.4955, moved by 2e-05 | main-15 | a |
| `texture.polyphony_variance` | 2 | 0.1112, moved by 6.9e-05 | main-15 | a |
| `texture.register_occupancy` | 2 | 0.7098, moved by 3.6e-05 | main-15 | a |

**What (b) and (c) mean here.**

- **(b), 14 melody metrics:** the value comes from a guessed melody part, and the value's text does not say so. The other nine do name the
  part, but as "lead tracks ARP" in main-15, as if it were known. The confidence value is no
  hint either: it says how much material was measured, not how the part was found (read).
- **(b), `arrangement.polyphony`:** it counts one pitch twice when two notes of it overlap. Counting distinct pitches gives the same value
  before and after shortening in both songs (ran: 0.5716 and 0.5672), so the double count is the whole move.
- **(c), 15 cards:** seven say "Lead track, else the pitched track with the highest mean pitch". The program merges all lead parts and has a
  theme step in between (read in the source; ran in main-24). Eight say only "melody line".

**Also seen.**

- 18 of the 29 metrics added since E64 moved at the same export in the four songs. Eight of them are the `_v2` forms of marked metrics.
  None has a mark. Whether all 18 have the same causes was not checked.
- E64's largest single move, `melody.leap_recovery` from 1.0 to 0.018, started from a default value for "no leaps". Today the plan gives
  "unknown" there (ran).
- The program gave no warning at export or import that roles, themes or note lengths were lost (ran, four songs, without
  `--export-report`). It did say once that it guessed a bass part (main-24).

## 3. Draft of the new entry (not registered, not frozen)

**Title.** Metrics keep their value when a file carries everything they read.

**Hypothesis.** For each of the 39 metrics: when notes, part roles, theme tags, chords, sections, tempo and metre are the same before and
after a MIDI export and import, the value is the same.

**Songs.** 480 new ones, none of which exists before the entry is frozen.

| Group | Songs | How made | Why |
|---|---|---|---|
| A | 120 | offline generator, presets in fixed order | ordinary songs; overlaps were common in the trial (3 of 3) |
| B | 180 | as A, two lead parts with a sound that a plain import does not read as a lead | puts 22 of the 23 melody metrics at risk |
| C | 180 | written at random by a script outside the product, declared themes, half without a lead part | theme tags, odd roles, overlaps |

**Proof that they are unused.** The seed of song *i* is the start of sha256(freeze commit, *i*). Nobody can know it before the freeze. The
note hash of each song is also compared with the open song indexes; a match removes the song and is listed. E64's 24 songs and the six
made songs of this page are never used.

**Build.** One build, named by commit, with MG-3923 in it. All arms run on it. It must pass the plants below first.

**Base.** The song in the form that a MIDI file can hold: overlapping notes of one pitch shortened by a script outside the product, notes in
the program's order.

| Arm | Compared with the base | Purpose |
|---|---|---|
| 1. File with all marks | must not move | the test |
| 2. Project saved again | must not move | the metric alone, without MIDI; where both files are equal byte for byte it is reported as no test |
| 3. Plain file, compared with the unshortened song | expected to move | shows which metrics are at risk in this song |

**Input check before any value is read.** A MIDI reader written from the standard, not product code, compares notes, lengths, velocities,
parts, roles, themes, chords, sections, tempo and metre of arm 1 with the base.

**Tolerance: 1e-9 for all 39.** It is the tolerance that most relations in the metric cards already had before E64 (903 of 1,116 rows,
read). Equal inputs should give equal results; the rest covers rounding when notes are added in another order. In the trial another note
order moved three audio metrics by at most 4e-10 (ran). E64's smallest recorded move is 5e-6, so this tolerance would excuse none of them.
A wider one for audio is not allowed.

**Rules fixed beforehand, per metric.**

| Finding | Kind | What follows |
|---|---|---|
| Input check fails for a song | (a) | The song does not count for any metric; the export fault is reported. More than 5% such songs: the entry has no result |
| Inputs equal, value moves by more than 1e-9 or changes to or from "unknown" | (b) | One case is enough: the mark stays and the repair is named |
| No move, but the card does not name what the metric reads | (c) | The mark stays until the card is right; no new songs are needed |
| No move, at risk in 130 songs or more | pass | The mark may be lifted, with the sentence below |
| No move, at risk in 59 to 129 songs | weak pass | The mark stays; the count is reported |
| At risk in fewer than 59 songs, or no value | not tested | The mark stays |

**Multiplicity.** The comparison is exact, so there is no p value. If 5% of the songs at risk would move, 59 songs without a move have a
chance of 0.05 and 130 songs 0.0013. Times 39 metrics that is 0.05 for all together. The bound holds for songs made this way only.

**What is said afterwards.**

- *Pass:* "The value of this metric is kept when the song or file carries roles and themes. On a plain MIDI file the melody part is guessed,
  and the value can't be compared with the plan's." For Table 2 metrics: "Export shortens overlapping notes of one pitch; compare after
  that step."
- *Some pass, some fail:* each metric gets its own line. There is no sentence about "the metrics" as a whole.
- *Always:* E64 stays as recorded (against its criterion, 39 metrics). The new entry does not replace it.

**Plants.** The run starts only if each is caught.

| Plant | Must give | Trial |
|---|---|---|
| Nothing changed | 0 moves | ran: 0 |
| One note one tick shorter | moves | ran: 10 of 39 |
| One melody note a semitone higher | moves | ran: 18 of 39 |
| Lead role removed in a song with theme tags | caught by the input check | ran: **0 of 39 moved**, so values alone miss it |
| Theme tags dropped in a song without a lead | moves | ran: 19 and 21 of 39 |
| One value changed by 2e-9 in a copy of the answer; another by 5e-10 | first caught, second not | not run |
| The same file on both sides | refused as no test | not run |
| "Unknown" on both sides | not tested, never a pass | not run |
| A metric missing from one answer | stop | not run |

**Cost.** Offline. About 5 seconds per song in the trial, so about 40 minutes for 480 songs (inferred).

## 4. What engineering must do first

| # | Repair | Id | Acceptance test | Plant |
|---|---|---|---|---|
| 1 | The studio export with marks also carries theme tags and sections | **MG-3923** (pending in the ledger copy, built on a branch) | A song without a lead part but with declared themes: 0 of all metrics move | theme tags left out |
| 2 | Every metric that reads the melody says which part it read and whether that was marked or guessed | MG-3974 covers the import only; MG-1107 is nearest. The metric text has **no id** | The 14 metrics name the part; a plain file says "guessed" | "guessed" and "marked" reported alike |
| 3 | The 15 cards state the real melody rule | **MG-2067** AC-4, MG-1107 | The rule is the same text in every card that reads the melody | one card with the old rule |
| 4 | `arrangement.polyphony`: count one pitch once, or say in the card that it counts twice | **no id** | Two overlapping notes of one pitch count as one | the present count |
| 5 | The export says that it shortened notes, without being asked | MG-2616 AC-2 (in the export report); MG-4005 lists roles and motifs | main-13: one line with the count | the line left out |
| 6 | Cards show the mark | **MG-4367** (reserved) | exactly the 39 | one name removed; add a decision on the eight `_v2` forms |

Repairs 1 and 3 are needed before the entry; 1 for every melody metric, 3 for the 15 metrics of kind (c). Repair 4 changes a value and
needs a new metric version.

**Two items that do not help, or are out of date (read).** MG-4177 reads roles from part names, but by the lead's note only in the window's
own import; the command line that E64 used stays as it is, and names such as HORN or VIOLIN name no lead role. MG-1107's text says that the
development and expressive metrics use another melody rule; in this build only their cards do.

## 5. Check of the method: three metrics argued from (a) into (b)

1. **`melody.leap_recovery`.** *Case for (b):* the notes are identical, yet the value goes from 1.0 to 0.018 with full confidence. A measure
   of what is heard should not depend on a label. *Outcome:* **partly holds.** Which part is the melody can't be read from the notes alone,
   so the role is a proper input and (a) stays. The start value 1.0 was a fault of the metric, repaired since.
2. **`arrangement.polyphony`.** *Case for (b):* `texture.polyphony_mean`, which counts distinct pitches, moved by only 2e-5 on the same songs.
   *Outcome:* **holds.** The double count explains the whole move. Its kind is now (a) and (b), and repair 4 is new.
3. **`development.novelty_ratio`.** *Case for (b):* neither the value's text nor the card lets a reader see that another part was scored.
   *Outcome:* **holds** for the missing notice, not for the arithmetic. The same gap was then found in 13 more metrics.

So (a) alone was too kind to the metrics: 22 of the 39 also have a fault of kind (b) or (c), and 17 have (a) only.

## Proposed sentences for the papers (not applied)

**1. E64, `docs/lab/paper/manuscript.md`**

```text
OLD: although its own pass rule failed on two other metrics | 3d1f30a5 |
NEW: although its own pass rule failed on two other metrics. On four of the songs, a later build gave the file's values exactly once roles, theme tags and overlapping notes were changed in the plan as the export changes them (`lifting-the-e64-marks.md`) | 3d1f30a5 |
```

**2. E64, `docs/lab/paper/technical-report.md`**

```text
OLD: and 28 moves remained in the two songs with overlapping notes of one pitch.
NEW: and 28 moves remained in the two songs with overlapping notes of one pitch; on a later build they stopped when those notes were shortened before the comparison (`research-review-audit/lifting-the-e64-marks.md`).
```

## Limits

- The small runs used build 751711186f, not E64's build. Three of the four songs gave the recorded set of moved metrics except for one or two
  names; main-13 gave it exactly.
- Four of E64's 24 songs were taken apart. For the other six moved songs the cause is inferred.
- Notes were compared with the program's own import, not with an outside reader. The draft asks for the outside reader.
- The random songs of the trial used a theme name that they did not declare. Their plan marks were refused, so they say nothing about
  `--plan-marks`.
- A first version of the shortening rule missed notes that start together. Corrected before the numbers above; the four-song result did not
  change.

**Scripts** (folder `lifting-the-e64-marks/`): `recorded.py` (recorded moves), `causes.py` (causes apart), `themes.py` (role and plan marks),
`new_songs.py` and `lead_sound.py` (songs at risk), `plants.py` (planted faults).

## Second reading by the research lead (2026-12-23, 08:25 EST)

I ran `recorded.py` and `causes.py` again on main-13 with the same build: 15 metrics move as recorded, 0 after the notes are shortened first. The other three songs, the role and theme runs and the plants were read, not repeated.
Both pairs are applied. What follows from this page is in ruling 261. The draft waits for the repairs 1 and 3 and for the owner.

### The 18 newer metrics that moved (08:49 EST, run by the research lead)

`newer.py` compares plan and plain MIDI file on main-09, 13, 15 and 24 (build 751711186f, tolerance 1e-9). 29 metrics are newer than E64; 18 moved in at least one song:

| Metrics | Moved in |
|---|---|
| `form.structureness_long`, `form.structureness_mid`, `form.structureness_short`, `pitch.relative_register_shift_jsd`, `texture.relative_register_occupancy` | 13, 15 |
| `harmony.cadence_strength_v2`, `harmony.melodic_anchoring_index`, `harmony.melody_onset_chord_tone_ratio`, `longform.final_resolution_v2` | all four |
| `melody.late_song_surprise` | 09, 24 |
| `melody.contour_variety_v2`, `melody.interval_entropy_v2`, `melody.leap_recovery_v2`, `melody.motif_recurrence_v2`, `melody.phrase_development_v2`, `melody.pitch_entropy_v2`, `melody.range_usage_v2`, `melody.stepwise_ratio_v2` | 09, 15, 24 |

The last row holds the eight `_v2` forms of marked metrics. The other 11 newer metrics did not move in these four songs; that does not show that they never do.

Engineering ids for the repairs in section 4 (reserved by the lead, 2026-12-23): MG-4381 (melody metrics say "marked" or "guessed"), MG-4382 (`arrangement.polyphony` counts a pitch once).
