# Non-writer check of the deviation notes 002 (RP-211, RP-213, RP-217..222)

Date: 2026-12-10 (EST). Reviewer: a doc-only non-writer agent. It wrote none of the protocols, the 001 notes, the two
checks of the 001 notes or the 002 notes.

Outcome-blind statement: written without opening rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log,
any run folder or run output, and without opening, listing or searching any held-out path. Nothing was built, run,
sent or bought; no token taken. 0 USD. Product source was read only, by fixed-string search and short reads, at HEAD of
research/paper (116980959): `src/cli/studio_album_export.cpp` (`cmdExport`), `src/export/package.cpp`
(`midiExportReportLines`, `makeExportDropReport`, `ExportDropReport::toJson`, `exportBundle`),
`include/midigenesis/midi/smf.h`, `include/midigenesis/export/package.h`, `src/cli/studio_mgl.cpp` (`cmdRoundtrip`),
`src/cli/studio_music_inputs.cpp` (`smf diff`, `smf dump`, `smf write`), `src/midi/smf_doc.cpp` (`compareNotes`,
`covered`), `src/cli/studio_commands.cpp` (`snapshot`), `src/analysis/{analysis,metric_interval,metric_expressive,
metric_relations_data}.cpp`, and `scripts/experiments/e07/analysis.py` (the E07 step list).

Subject: `rp211-metric-falsification-residue-deviation-002.md` and `after-t6/rp213-, rp217-, rp-218-, rp-219-,
rp-220-, rp-221-, rp-222-*-deviation-002.md`, against `after-t6/check-rp213-217-deviations.md` and
`after-t6/check-rp208-222-deviations.md`.

## Verdict: FAIL (two narrow items must be fixed before the first case; everything else passes)

Every item of both checks has a disposition in a 002 note, and every fix but one does its job. The source claims all
hold. Two items need a short note 003 before the first song or case; neither needs any outcome:

| # | Note | Severity | Item |
|---|---|---|---|
| R-1 | RP-217 E3 (T11 counting) | major (can change the primary) | The `reported` / `unreported` split of `smf diff --drop-report` comes from `covered()` (`src/midi/smf_doc.cpp:185-198`). It accepts an item of **any** `.mid` target, including `variations/<name>.mid`, and it works per track row, not per event: one item on track LEAD marks every note difference of LEAD as reported. E1's report holds the variations' items too (`exportBundle`, `package.cpp:727-736`). So a real re-import loss on LEAD is hidden as "reported" whenever a variation has an overlap on a track of the same name, and E3 then makes it co-fire with an item E2 does not count. The song can end with no counted export defect. This also contradicts E2's own `variations/` exclusion. Fix: do not take coverage from the diff's `reported` list. Decide it in the analysis step from the diff's `diffs` rows and E1's items: a `notes` row of track T is covered only by `same_pitch_overlap` items with `target` = `full_composition.mid` and `trackName` = T, and only up to 2 differences per such item (a shortened note shows as 1 lost + 1 added); any excess, and any `tempo` or `metre` row, is `m11`. Either run the diff without `--drop-report` or ignore its `reported` / `unreported` lists. |
| R-2 | RP-213 E1 ("became unknown counts as flagged") | major (rule gap, changes counts) | The control now counts a known -> `unknown` change as flagged, but neither the protocol nor note 001 says what a known -> `unknown` (or `unknown` -> known) change is in a **case**. Technical failure is only a crash or timeout (protocol §3), and D7's tolerance compares two numbers. A control that can be flagged by a status change while the case under test cannot fail on one makes the control easier to pass than the test is to fail. Fix: one definition for both. "Differs" means the values differ beyond D7's tolerance or the known/unknown status differs. In a case, a status change is a violation, listed in its own column "violation (status changed)" with the unknown reason text. R05's "out of range" and R11's "map not computable" keep their own rules and come first. |

## 1. Check 1: every listed item fixed, and the fix works

### 1.1 `check-rp213-217-deviations.md`

| Item | Where | Fixed? | Source checked |
|---|---|---|---|
| F-1 (T9 on `key_change`, MusicXML merged) | RP-217 E2 | yes | `makeExportDropReport` writes only `same_pitch_overlap` and `key_change` items for MIDI targets and merges `score->drops` with target `score.musicxml` (`package.cpp:217`, 655-675). E2 reads only `full_composition.mid` items and excludes both kinds from T9, so `key_change` never counts. Note: at this source T9 can therefore never fire (no other MIDI kind exists). Keep the row, and state that in the report rather than read a zero column as evidence. |
| O-3 (report source) | RP-217 E1 | yes | `cmdExport`'s `format == "mid"` branch (`studio_album_export.cpp:169-189`) writes `song.mid` and a manifest with no export report; `--format package` calls `exportBundle`, which writes `export_report.json` (`package.cpp:786`, schema `midigenesis.export_report`, fields `target`, `kind`, `disposition`, `track`, `trackName`, `tick`, `pitch`, `detail`). The folder is `song/` (`kSongStem` = "song"). Both paths use `compositionToSmf` with the default V3 (`smf.h:105`), so the package's `full_composition.mid` has the same writer as `--format mid`. The package export also renders `preview.wav` (`BundleOptions::renderAudio` defaults true): time only, no change needed. |
| T5 > 0.20 | RP-217 E4 | yes | as the check asked. |
| T6 scope + 2 boundaries | RP-217 E5 | yes | plus an `unknown (scope not readable)` fallback, which is the honest outcome. |
| T7 modal | RP-217 E6 | yes | `unknown (modal brief)` is better than the parent-scale option, for the reason the note gives. |
| M11 E07 variant | RP-217 E3 | partly | the variant and the commands are right (they are E07's steps, `scripts/experiments/e07/analysis.py:37-49`), and the order T10, T9, T11 is right. The coverage mechanism is R-1. |
| O-4 (`mg_oracle_smf`) | RP-217 E8 | yes, as a rule | deadline before the first song; `not_run` otherwise. |
| O-5 (T3 field) | RP-217 E7 | yes | `cmdRoundtrip` sets top-level `outcome` = `fails` or `holds` and per-property `held` / `failed` / `skipped` (`studio_mgl.cpp:237-245`, schema at 392-397); a plan that does not load fails with `studio.parse.mgl` (l.231). |
| F-2 (target track) | RP-213 E1 | yes | `melodyTracks` (`metric_interval.cpp:16-30`) takes Lead, then motif-tagged non-bass tracks, then the highest mean pitch; every non-drum track reaches all three. (The note leaves out the motif fallback; harmless under "every non-drum track".) |
| F-3 (R05) | RP-213 E2 | yes | `expressive.velocity_contour_correlation` is `relpitch` in `metric_relations_data.cpp:257` and Pearson(pitch, velocity) over the melody line (`metric_expressive.cpp`), so NA under the new rule, as stated. |
| O-1 (transform, scoring) | RP-213 E3 | yes, as a rule | `smf dump`, `smf write --from ... --layout events`, `snapshot` and `analyze --all --input ... --json` all exist (`studio_music_inputs.cpp:535,564,173-175`, `studio_commands.cpp:178`, `studio_album_export.cpp:842`). |
| O-2 (R11 list) | RP-213 E4 | yes, as a rule | unlisted failures counted apart, never NA. |
| 213-5 citation | RP-213 E4 | yes | `cv()` (`analysis.cpp:127-133`) divides by `v.size()`: population SD. |

### 1.2 `check-rp208-222-deviations.md`

| Item | Where | Fixed? | Comment |
|---|---|---|---|
| K-1 `undeclared` | RP-220 002 K-1 | yes | exactly the required wording, plus `not_run (relation not in list)`. |
| K-2 A4 validity, 220-2 wording | RP-220 002 K-2 | yes | FX-A4-F is the tempo fail and FX-A4-F2 the key fail (protocol l.56-57, 001 l.34), so the split matches what each fixture tests. |
| K-3 independent read, cause order | RP-218 002 K-3 | yes, one minor gap | see minor M-1. |
| K-4 DEV list bound | RP-219 002 K-4 | yes | the renumbering to deviation 003 is clean and named in the header order. |
| K-5 C01 single pitched track | RP-211 002 K-5 | yes | `harmony.chord_tone_ratio` pools on-beat notes of every pitched track and reads `c.chords` (`analysis.cpp:236, 250-258`), as stated. |
| K-6 stall rule | RP-222 002 K-6 | yes | recorded process ids only, matching the project's rule. |
| K-7 driver's own manifest | RP-218, RP-221 (and RP-220 for E31) | yes | sha256 tested against the writer's record and the committed file. |
| A3 estimator note | RP-220 002 | yes | relative and parallel confusions counted apart, still `violated`. |

## 2. Check 2: the writer's flagged choices

| Choice | Decision | Reason |
|---|---|---|
| RP-217 `variations/` exclusion (E2) | **keep** | The variations are made from the song by `makeVariation` with their own seed and are not the kept song. Counting their items would charge the song for files nobody listens to as the song. The exclusion must also govern T11 coverage (R-1). |
| RP-217 `reported` / `unreported` counting (E3) | **change** | See R-1: the product's coverage is per track row and accepts any `.mid` target. Also, `key_change` items carry `trackName` "" (a string, not null; `package.cpp:665`, `toJson`), so `covered()` reads them as naming a track called "", not every track; the note's "covered only by a `key_change` item" sentence is then nearly empty. R-1's rule makes it moot. |
| RP-213 "became unknown counts as flagged" (E1) | **keep, only with R-2** | A status change does show the component reacts to the class, so voiding the pair would be wrong. But the same definition must apply to the cases, or the control is easier to pass than the test is to fail. |
| RP-213 identity control (no-change control, E3) | **keep** | It is the right guard: without it a change made by the dump-and-write step itself would be counted as a violation. `smf diff --what events` returns `identical` on a null `first_difference` (`studio_music_inputs.cpp:146-168`), so the test is exact. |
| RP-220 tempo-side `undeclared` (K-1) | **keep** | It is the same rule turned round, and the only consistent one: an undeclared band cannot be held or violated. A seam declaring neither stays `not_applicable (not declared)`. |
| RP-220 A4 validity split (K-2) | **keep** | Each part rests only on the fixture that tests it (FX-A4-F tempo, FX-A4-F2 key), and the key part also requires A3 valid. Waiting the tempo part on a key fixture would block a valid measure for no reason. The report shows both statuses. |

## 3. Check 3: items still open and their deadlines

| # | Item | Deadline stated? |
|---|---|---|
| R-1 | RP-217 T11 coverage rule (above) | must be added: note 003, before the first song |
| R-2 | RP-213 one definition of "differs" for controls and cases (above) | must be added: note 003, before the first case |
| M-1 (minor) | RP-218 cause 2 does not say on what basis "the independent read differs from the source events": raw ticks would make every export at another ticks-per-quarter an export defect. State: compared after rescaling to the source's ticks per quarter, notes exact, tempo and metre maps exact. | add to note 003 or the scoped brief, before the first row |
| M-2 (minor) | RP-217 T9 cannot fire at this source (§1.1); the report says so beside the column. | before the report; no case depends on it |
| RP-217 E5 | boundary value and scope field names, in the N1 run log | before the first song (stated) |
| RP-217 E8 | `mg_oracle_smf` commit, path, sha256, in the scoped brief, else T12 `not_run` | before the first song (stated) |
| RP-213 E2-E4 | R05 INV/NA lists, transform paths, scoring commands, identity results, R11 list, `cv()` citation, in the enumeration commit | before the first case (stated) |
| RP-219 | deviation 003 (filled slots, K-4 result) | before the first call (stated) |
| RP-220 | FX-A4-F2 from MG-1161; the key part stays `not_run (fixture missing)` until then; E31 manifest check | stated (fixture: key part blocked until it exists; manifest: before the first row) |
| RP-211 | K-5 rule in the 211-1 fixture commit; track count checked | before any studio call / before any analyze on C01 (stated) |
| RP-218, RP-221 | K-7 manifest checks | before the first row (stated) |
| RP-222 | K-6 stall rule | in force now, before the first leg (stated) |

Every open item has a before-first-case deadline once R-1, R-2 and M-1 are given theirs in note 003. No other
open rule was found.
