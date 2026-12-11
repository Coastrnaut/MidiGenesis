# Check of the RP-213..RP-217 deviation notes 001 (before any case)

Checked 2026-12-10 (EST) by a non-writer reviewer who wrote neither the protocols, the red-team review nor the notes.
Outcome blind: no rulings file, cells file, MidiGenesis-out content, lane log, run output or holdout path was read.
Nothing was built, run or committed. Arithmetic was recomputed in a scratch script (`python -I`, outside the repo).

Subject (at HEAD eefb4ae8b): `after-t6/rp213-deviation-001.md` .. `rp217-deviation-001.md`, against
`after-t6/review-rp213-217.md` and the five protocols. Product source read only, by fixed-string search:
`src/export/package.cpp`, `src/cli/main.cpp`, `src/cli/studio_album_export.cpp`, `src/cli/studio_core.cpp`,
`src/cli/studio_music_inputs.cpp`, `src/analysis/{analysis,metric_registry,metric_relations_data,metric_interval,
metric_seam,metric_song,metric_expressive}.cpp`, `tests/oracles/`, the four album fixtures, and REV-12 M3/M11.

## Verdict: FAIL (3 items must be fixed before the first case; the rest are keep or minor)

The notes are careful and nearly all of the review is answered, both blockers included. Three fixes don't yet do
their job. Each one can be repaired with a short deviation note 002 before the first case, and none of them needs any
outcome:

| # | Note | Severity | Item |
|---|---|---|---|
| F-1 | RP-217 D1 (T9 vs non-defects) | blocker-level (primary affected) | The note says `midi_key_approximated` is not a defect. But `midiExportReportLines` (`src/export/package.cpp:631-636`) prints `export_drop: key_change=<n>` for every key approximation, so T9 fires on the same event and the song counts in the export column of the primary. The bundle drop report (`makeExportDropReport`, l.655-675) also merges MusicXML drops (`score->drops`) into the same `export_drop` lines, so a MusicXML-only loss would count as a MIDI-song defect. Fix: T9 fires only for kinds other than `key_change` whose target is a `.mid` file. Name the command whose report lines are read: a fresh `studio export --format package` of the kept plan, or the lane's own report. |
| F-2 | RP-213 D2 (target track) | major (213-2 not fully answered) | "Target track = first non-drum track in file order with at least 8 notes" is BASS in all four fixtures (DRUMS, BASS come first). The `melody.*` metrics read only `TrackRole::Lead` tracks (`metric_interval.cpp:16-19`). The `song.melody_*` and `seam.pitch_jump/closing_*` metrics read the melody line too. So the pitch, interval, song and seam class controls perturb a track those components never read, and their pairs are void by design: the same flaw 213-2 asked to remove. Fix: apply each class perturbation to every non-drum track. If that is too much, apply it to the first LEAD-role track and the first non-drum, non-lead track, and for the seam class to whichever of them sounds in the last bar before the boundary. |
| F-3 | RP-213 D4 (R05 via the transpose column) | major (213-4 partly answered) | "R05 INV only when the MG-712 transpose cell is `relpitch` or `pchist`" uses transposition invariance as a stand-in for inversion invariance. That fails for metrics that read signed pitch: `expressive.velocity_contour_correlation` is `relpitch` (`metric_relations_data.cpp`) but is Pearson(pitch, velocity) (`metric_expressive.cpp:53`), and its sign flips under p -> 2t - p. The pitch-centroid and octave-band readers have the same problem: under inversion `pchist` permutes the bins as a mirror, which keeps entropy and counts unchanged, but a histogram compared against a key profile changes. Fix: under R05 a component is INV only when its value depends on interval magnitudes, or on pitch-class counts without their labels. Any component that reads pitch direction, signed intervals, pitch-velocity correlation or absolute register is NA. The enumeration commit lists those components by name. |

## 1. Dispositions (every finding exactly once; does the fix answer it?)

40 findings, 40 dispositions, none duplicated or missing (213: 10, 214: 5, 215: 6, 216: 7, 217: 12; counts in each
note match its table).

| Finding | Answered? | Comment |
|---|---|---|
| 213-1 blocker | yes | The review allowed "a fixed recipe": 4 fixtures x 50 seeds, one song per case, and a narrowed bound with an honest independence caveat (3/200 overall, 3/50 per plan). `studio export --input` passes the global `--seed` to the compile (`studio_core.cpp:921` `readLegacy(input, fmt, seed.value_or(1), ...)`), so the seeds really vary the song. |
| 213-2 major | partly | See F-2. The rest of D2 is good: an original control reported apart and a separate void count. |
| 213-3 major | yes | The remap is fixed, a bijection and not a pitch-class permutation (checked). The named set and pass rule are clear. |
| 213-4 major | partly | Precedence, the new classes and R01/R06/R10 are good. R05 has the problem in F-3. |
| 213-5 major | yes, improved | The review's mean formula was correctly flagged as wrong for `rhythm.density_consistency`. The registry text does not say which SD is used; the code does: `cv()` in `analysis.cpp:127-133` uses the population SD, so 0.666667 -> 0.717157 applies. Cite that line in the enumeration commit. |
| 213-6 .. 213-10 | yes | Tolerance, bound wording, R05 octave folding and the R06 full mirror are all fixed. |
| 214-1 .. 214-5 | yes | The commands match `studio_album_export.cpp:790,842` examples. P90 at n = 4 is the maximum, and the note says so. |
| 215-1 .. 215-6 | yes | T-fill is recomputed below. The window rule wording leaves T-pass and T-fail unchanged. |
| 216-1 .. 216-5, 216-7 | yes | The 25 is now correctly a minimum (a bass pedal on F4 can add more). |
| 216-6 minor | yes, different rule | D_lock = max(n_missing, n_extra) keeps the planted case at 1. A deletion plus an unrelated addition counts 1, not the review's 2. That is acceptable for a must-be-0 measure, and both counts are listed. Keep. |
| 217-1 blocker | partly | See F-1. The unit, stage rule, T1-T4, T13, the strict variants and the brief-key source are good. |
| 217-2 .. 217-12 | yes | The true-class table and the crosswalk-before-first-cell rule, the a-c-b precedence, mock repair kept apart, the manifest rule and the denominators all answer the review. |

## 2. Recomputed values (all reproduce)

- RP-213 D1: i = 1..200, fixture (i-1) mod 4 + 1 gives 50/50/50/50. The seeds 7004001..7004200 and R10's 7004501..7004700
  do not overlap the 7001-7003, 7101-7110 (RP-214), 7200-7205 (RP-216) or 7301 (RP-215) seeds.
- RP-213 cells: the original table has 55 non-NA cells (8+9+8+7+7+4+6+6), plus harmony 7, arrangement 5, song 5 and
  seam 5, giving 77. Then 77 x 200 = 15,400 and 77 x 12 = 924.
- NC1: gcd(37, 128) = 1, so the map is one-to-one on 0..127 (all 128 images distinct). It is not a pitch-class
  permutation. 60->55, 62->1, 64->75, 65->112, 67->58, and the step 60-62 becomes |55-1| = 54. All correct.
- R11 example: population 0.666667 -> 0.717157 and sample 0.615100 -> 0.690161, both correct. The product uses the
  population SD.
- RP-215 T-fill: boundaries 5, 8, 13, 25 (bar 9 dropped by the 1-bar rule) give 5 segments. M1 fails; M2 passes (5, 13
  and 25 are exact hits, and 8 is more than 1 bar from any declared boundary); M3 is 3/3. Energies are 3.15, 8.57
  (136/8 = 17 x 64 / 127), 20.16 and 30.24, so rho = 1. The 12.09 vs 11.65 note-weighted vs bar-mean figures for T-fail
  CHORUS are also correct.
- RP-216 D1: the fixture SECTION/MUTE lines confirm all five rows: F2 KEYS muted in B1 = bars 21-28, F3 CHORDS absent in
  BUILD1 = bars 25-32, F4 KEYS muted in CHORUS1 = bars 21-28. That gives 3 x 5 = 15 P2 and 2 x 5 = 10 P1 pairs, 25 in
  all. F3 (c) 49-50 is correctly left out, because CHORDS plays in CHORUS1 (bars 33-48). D6: one locked note moved one
  tick gives n_missing 1 and n_extra 1, so D_lock = 1.
- RP-217 trigger names, each found by a fixed-string search in src or tests: `export_drop` and `midi_rewritten`
  (main.cpp, package.cpp), `midi_key_approximated` (package.cpp), `arrangement.register_collisions`,
  `seam.cadence_at_boundary`, `song.melody_chord_tone_time`, `stop_reason_raw` (src/ai/audit.cpp and others),
  `roundtrip` (studio_mgl.cpp), `smf diff` with `what` = events|notes|maps (studio_music_inputs.cpp:123-125), `--all`,
  and `--format mid`. `mg_oracle_smf` is not in src: it is a test target (`tests/oracles/fileformat/smf_main.cpp`).
  See O-4.

## 3. The writer's own choices

| Choice | Keep/change | Reason |
|---|---|---|
| T5 `arrangement.register_collisions` > 0.10 | **change to > 0.20** | The registry's own expected band for this descriptor is 0.0-0.2 (`metric_registry.cpp:151-153`), so 0.10 would call songs inside the product's normal band defective. The upper band edge, 0.20, matches how T8 uses its band's lower edge. Keep "> 0" as the strict secondary line. |
| T6 cadence on fewer than half of the boundaries | **keep, with two additions** | The registry gives no threshold (band 0-1, `metric_seam.cpp:359-360`), so one half is the writer's own pick and should be labelled that way in the report. Add: (a) drop boundaries whose cadence scope is `diagnostic_polyphonic` or `diagnostic_unquantised`, as the product's own consumer rule requires (`metric_seam.cpp:28-30`, MG-753 FR-023); (b) T6 cannot fire with fewer than 2 known boundaries ("unknown" otherwise). |
| T8 `song.melody_chord_tone_time` < 0.5 | **keep** | This is the lower edge of the registered guard band 0.5-1.0 (`metric_song.cpp:278-283`), as the note says. |
| `midi_key_approximated` not a defect | **keep, but fix T9 (F-1)** | The reasoning is right: the SMF key signature holds only major and minor, no note changes, and the exact key is kept in an `mg:key` text event (package.cpp:615-626). As written, though, T9 contradicts it through `export_drop: key_change`. |
| M11 in the export class | **keep, with conditions** | REV-12 M11 has two variants. The compile -> decompile -> compile variant (X5/X8) is a compile-stage measure that overlaps T3. Only the SMF export -> re-import variant (E07) belongs in the export class, and the note should name it and the command that computes it. REV-12 also says every X5 loss was a same-pitch overlap. One overlap therefore fires T10 (`midi_rewritten`), T9 (`export_drop: same_pitch_overlap`) and T11 (M11 < 1). That doesn't change the primary (songs with at least 1 export defect), but it triples the secondary "defects per class". Add one rule: an overlap that shows under T9, T10 and T11 counts as one defect under `midi_rewritten`, and the others are listed as co-firing. |

Also on T7 (not asked, but the same table): REV-12 M3 returns major or minor only, and modal targets are judged by
pitch-class set alone (rev12-metric-validity.md:734-742). A modal brief key (for example a dorian KEY, which the exporter
supports through `modeText`) would fire T7 by construction. Fix: for a modal brief key, compare against its parent
major/minor scale, or report T7 as "unknown (modal brief)". Decide before the first song.

## 4. Rules still open, and whether they have a deadline

| # | Item | Deadline stated? | Needed |
|---|---|---|---|
| O-1 | RP-213: the tool that applies R01-R07/R11 to a song and the command that scores the transformed song are not named (`src/analysis/metamorphic_harness.cpp` has a velocity_scale relation that could be reused). | no | Name both in the enumeration commit, before the first case. |
| O-2 | RP-213 D5: which components are "map not computable" for R11. | implicit | List them in the enumeration commit, before the first case (not when they fail to compute). |
| O-3 | RP-217 D1: the source of the export report lines for kept songs (fresh export, which command, or the lane's log). | no | Before the first song (part of F-1). |
| O-4 | RP-217 T12: `mg_oracle_smf` is a test target, and the protocol allows only "copied released or bin-root binaries". Which build supplies it, and its sha256, is not stated. | no | Name it in the scoped brief, before the first song. Otherwise T12 is "not run". |
| O-5 | RP-217 T3: which field of `studio mgl roundtrip` output counts as "reports a difference". | no | Name the JSON field before the first song. |
| O-6 | RP-217 T7 modal briefs (above). | no | Before the first song. |

The remaining deferrals all have a deadline before the first case, pair, cell or count: RP-213's enumeration commit,
RP-214's binary-refusal note, RP-216's binding note, the S3 field and missing context inputs, RP-217's N3 crosswalk, the
MG-1044 note and the N5 manifest. The N5 manifest waits on T6, but T6 already blocks it.

## Items for deviation notes 002 (before the first case)

1. F-1: limit T9 to non-`key_change` kinds with a `.mid` target, and name the export-report source (O-3).
2. F-2: class perturbations reach the tracks the components read (every non-drum track).
3. F-3: R05 INV only for components that read interval magnitudes or unlabelled pitch-class counts; components that
   read signed or absolute pitch are NA and are listed.
4. T5 threshold > 0.20. T6 gets the scope exclusion and a minimum of 2 known boundaries. T7 gets a modal-brief rule.
   M11 is limited to the E07 variant, with one counting rule for overlaps.
5. O-1, O-2, O-4 and O-5 are named in the enumeration commit or the scoped brief.
