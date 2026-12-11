# RP-217 deviation note 002 (2026-12-10, before any case ran)

Protocol: `rp217-n1-n3-n5.md`, fixed at b1e5f72cf. Earlier note: `rp217-deviation-001.md` (commit eefb4ae8b, blob
sha256 4feb760881e75376b2d5109aed7361708b57b96a510f8bc719acc2c4ed182aaf). Check answered:
`check-rp213-217-deviations.md` (non-writer check, commit 90689f6ae, blob sha256
43029dc2a43135ff0aae9e927a5197ef0473527d79548c72f21d90f8bbfe1ad0): F-1, the writer's-choice rows of its section 3 for
T5, T6, T7 and M11, and open items O-3, O-4, O-5 and O-6.

Written 2026-12-10 (EST) by a research writer agent who wrote neither the protocol, note 001 nor the check. Outcome
blind: no rulings file, cells file, checkpoint, MidiGenesis-out content, lane log, run output or holdout path was read,
and no song, cell or record of N1, N3 or N5 has been read or run. Nothing was built, run or sent. 0 USD. The protocol
and note 001 are not edited. Where this note differs from note 001 or the protocol, this note governs; every rule below
holds from the first song on.

Read for this note (product source and research text, read only): `src/export/package.cpp` (the export report:
`midiExportReportLines`, `makeExportDropReport`, `ExportDropReport::toJson`, `exportBundle`),
`include/midigenesis/export/package.h` (the `ExportDrop` fields and kinds), `src/cli/studio_album_export.cpp`
(`cmdExport`), `src/cli/studio_mgl.cpp` (`cmdRoundtrip`), `src/cli/studio_music_inputs.cpp` (`smf diff` output),
`src/analysis/metric_seam.cpp` and `metric_registry.cpp` (guard text), `tests/oracles/CMakeLists.txt`, the E07 step list
in `scripts/experiments/e07/analysis.py`, and REV-12 M3 and M11 (`rev12-metric-validity.md`).

## E1. Source of the export report lines (O-3, part of F-1)

Note 001 did not say where the T9 and T10 lines come from. They now come from one source for every analysed song:

- **Command**: one fresh package export of the kept plan on the copied run binary (the same copies as the other N1
  steps): `studio export --input <kept plan> --seed <recorded seed> --format package --out <folder> --json`. The report
  read is `<folder>/song/export_report.json` (schema `midigenesis.export_report`; each item has `target`, `kind`,
  `disposition`, `track`, `tick`, `pitch` and `detail`). This is the export step of E07's registered sequence, so the
  same command is already used and checked there.
- **Why not the lane's own lines**: `studio export --format mid` writes its file with no export report at all (the
  `format == "mid"` branch of `cmdExport` builds the SMF without a report), so a song exported that way has no lines to
  read, and not every lane keeps its export messages. One command for every song keeps the source the same.
- **Seed**: the recorded seed of D3 (note 001). A song with no recorded seed has T9, T10 and T11 `unknown (no recorded
  seed)`: counted, not a defect, not clean.
- The export folder, the report file and their sha256 values are listed per song in the run log.

## E2. T9 and T10 rewritten (F-1)

The check showed that `midi_key_approximated` (not a defect under note 001) also produces an `export_drop:
key_change=<n>` line, and that the bundle report merges MusicXML drops into the same list. T9 and T10 now read the
items of E1's report as follows:

| Row | Fires when | Code |
|---|---|---|
| T9 | an item has `target` = `full_composition.mid` and a `kind` that is neither `key_change` nor `same_pitch_overlap` | `export_drop:<kind>` |
| T10 | an item has `target` = `full_composition.mid` and `kind` = `same_pitch_overlap` | `midi_rewritten` |

- `key_change` items are the key approximation of note 001: listed in their own column, never a defect.
- `same_pitch_overlap` items are the same events that other export paths print as `midi_rewritten:` lines (both are
  built from one list of rewrites in `package.cpp`), so they count once, under T10, and never also under T9.
- Items whose target is `score.musicxml` never count: MusicXML is not the MIDI song. Items whose target is
  `variations/<name>.mid` are listed and not counted, because those files are not the kept song. (Writer's choice: the
  check said "a `.mid` target"; the song file is the one `.mid` target that is the song.)

## E3. T11: M11 is the SMF export and re-import variant only (M11 row of the check)

- T11 uses only REV-12 M11's E07 variant (SMF export, then re-import). The compile, decompile, compile variant (X5, X8)
  is not used in N1, because it is a compile-stage measure that overlaps T3.
- **Command**: the rest of E07's registered sequence, on the copied run binary, after E1's export: `snapshot --input
  <folder>/song/full_composition.mid --out <reimport>.mid --overwrite`, then `smf diff --a
  <folder>/song/full_composition.mid --b <reimport>.mid --what notes --drop-report <folder>/song/export_report.json
  --json`. M11 = `exact` / `notes_a` from that diff output. T11 fires when M11 < 1.
- **One counting rule for one event under several rows**: an event counts as one defect, under the first code in this
  order: `midi_rewritten` (T10), `export_drop:<kind>` (T9), `m11` (T11). The other rows it shows under are listed as
  "co-firing" beside it and add no defect. For T11 the diff output says which differences an export report item covers
  (its `reported` list) and which none covers (its `unreported` list). A covered difference co-fires with the covering
  item's code; T11 is a defect of its own, code `m11`, only when `unreported` is not empty. A difference covered only by
  a `key_change` item still counts as `m11`, because a key approximation changes no note. (Writer's mechanism for the
  check's rule; flagged for the non-writer check.)
- The secondary line "defects per class" uses these counts; the co-firing list is reported beside it.

## E4. T5 threshold (section 3 of the check)

T5 fires when `arrangement.register_collisions` > **0.20**, not 0.10. 0.20 is the upper edge of the band the product
registry states for this descriptor (0.0 to 0.2), so a song inside the product's own band is never called defective.
This matches T8, which uses its band's lower edge. The strict secondary line stays at > 0.

## E5. T6 cadence rule (section 3 of the check)

- The one-half threshold is the writer's own pick: the registry gives no threshold for `seam.cadence_at_boundary`. The
  report labels T6 "threshold: writer's pick (one half); no product threshold".
- Boundaries whose cadence scope is `diagnostic_polyphonic` or `diagnostic_unquantised` are dropped before counting,
  as the product's own consumer rule requires (MG-753 FR-023, quoted in `metric_seam.cpp`). Their number is listed per
  song.
- T6 fires only when at least **2** boundaries with a known value remain after that. With 0 or 1, T6 is `unknown (fewer
  than 2 known boundaries)`: counted, not a defect, not clean. The strict variant uses the same remaining boundaries.
- The output field that carries each boundary's value and cadence scope is named in the N1 run log before the first
  song (with the index commit of D3). If the run binary's output does not give the scope per boundary, T6 is `unknown
  (scope not readable)` for every song, and no boundary is dropped or kept by guesswork.

## E6. T7 for modal brief keys (O-6)

REV-12 M3 can only return a major or minor key, and a modal target is judged by its pitch-class set alone. So:

- A brief key whose mode is neither major nor minor (for example dorian, or any other scale name) gives T7 `unknown
  (modal brief)`: counted, not a defect, not clean.
- Beside it, descriptive only: "realised key has the same pitch-class set as the brief mode (yes / no)", for the seven
  diatonic modes; other scales "not comparable".
- Better than comparing against a parent scale, because a mode has two candidate parents (the major scale and its
  relative minor), so a comparison would need a choice that M3's answer could then decide.

## E7. T3: the field read (O-5)

`studio mgl roundtrip --mgl <plan> --json` returns a top-level `outcome` of `holds` or `fails`, and one entry per
property P1..P5 with `outcome` `held`, `failed` or `skipped` (`cmdRoundtrip`). T3 fires when the top-level `outcome` is
`fails`; the code is `roundtrip_difference`, with the failed property ids listed. A plan that does not load (error
`studio.parse.mgl`) fires T3 with that code. A `skipped` property is listed and is not a defect.

## E8. T12: where `mg_oracle_smf` comes from (O-4)

`mg_oracle_smf` is a test target (`tests/oracles/CMakeLists.txt`), not a shipped binary, and the protocol allows only
copied released or bin-root binaries. The scoped brief, before the first song, names the recorded build that supplies
it: commit, the path of the copied binary and its sha256. Nothing is built for N1. Without that line, T12 is `not_run
(no copied oracle binary)` for every song, and the export class is reported on T9 to T11 only, labelled so.

## Deadlines

| Item | Fixed in | Deadline |
|---|---|---|
| E5 boundary value and scope field name | the N1 run log, with the D3 index commit | before the first song |
| E8 oracle binary (commit, path, sha256) | the scoped brief | before the first song |
| Everything else | this note | now |

## Disposition table

| Check item | Disposition | Where |
|---|---|---|
| F-1 (T9 fires on `key_change`; MusicXML drops merged) | fixed: T9 reads `full_composition.mid` items only, `key_change` and `same_pitch_overlap` excluded | E2 |
| O-3 (export report source) | fixed: one fresh package export per song, `export_report.json` | E1 |
| T5 > 0.10 | changed to > 0.20 (registry band edge) | E4 |
| T6 one half | kept, labelled writer's pick; diagnostic scopes dropped; at least 2 known boundaries | E5 |
| M11 in the export class | kept for the E07 variant only, command named; one counting rule for co-firing rows | E3 |
| O-6 / T7 modal briefs | fixed: `unknown (modal brief)` plus a descriptive pitch-class line | E6 |
| O-5 (T3 field) | fixed: top-level `outcome` = `fails` | E7 |
| O-4 (`mg_oracle_smf` source) | fixed as a rule; the build line is due in the scoped brief before the first song, else T12 `not_run` | E8 |

Counts: 8 items; 7 fixed in this note, 1 fixed as a rule with a named deadline (O-4); 0 rejected. Writer's choices
flagged for a non-writer check: the `variations/` exclusion (E2) and the `reported` / `unreported` counting mechanism
(E3).
