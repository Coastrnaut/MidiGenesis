# Implementation Plan: MIDI fidelity: markers, key changes and one export report for every MIDI path

**Branch**: `feat/mg-830-midi-fidelity` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/830-mg-830-midi-fidelity-markers-key-changes-and-one-export/spec.md`

## Summary

Close RP-178 F3-01, F3-02 and F3-04 (`docs/lab/eng-support/bug-audit/area-3-midi-render.md`). (1) MIDI import reads FF 06
markers into song sections (or reports each one it cannot use) instead of skipping them (`src/midi/smf.cpp`, pass 2
skip list). (2) Import keeps key signatures of any track as the song key or song key changes, reads the `mg:key` text
of SMF export version 3 at every key, reports conflicts and never invents a key (the chore chore/rp178-smf-export,
96a25022, landed first: undeclared key/tempo are not written). (3) Every MIDI export path (ws export, generate --out,
midi-export, mgl compile, album export, MCP `export.midi` and `song.export`) computes the SMF export report and shows the
same lines the legacy bundle shows (same-pitch overlap rewrites, key approximations): on stderr for the CLIs and as
result fields for MCP. Item 3 extends passed MG-648 under this new id; it does not reopen it.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), CMake script mode for the CLI test.

**Primary Dependencies**: none new. mg_core (midi, export, composer), mg_mcp (Qt-free), the legacy `midigenesis` CLI
(Qt-free), `midigenesis_ws` (cli_ws, Qt).

**Storage**: n/a (files written by existing paths; no format change of projects or workspaces).

**Testing**: CTest. `core.r6_smf_import_markers`, `core.r6_smf_import_key_changes` (mg_core_tests programs),
`unit.r6_mcp_export_report` (mg_core_tests program linking mg_mcp, Qt-free), `cli.r6_export_report_every_path` (CMake
script driving the built `midigenesis` and `midigenesis_ws`).

**Target Platform**: Windows x64.

**Project Type**: desktop app + CLIs + MCP server (single repository).

**Performance Goals**: import and export cost stays linear in events; the report is computed in the same pass as the
writer (no second write).

**Constraints**: mg_core and mg_mcp stay Qt-free; offline; no new exit codes; MIDI bytes unchanged for songs without
markers, key changes or rewrites (Clarification Q2); tests that pin bytes name SMF export version 3 explicitly.

**Scale/Scope**: 1 core module change (midi import), 1 shared report helper (export), 5 CLI paths, 2 MCP tools.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake; no new tool | pass |
| II Local-first, offline core | no network, no provider; core changes are pure C++ | pass |
| III Modular engines / safe integrations | MCP tools stay propose/read/export-only, no path argument added | pass |
| IV Verified MIDI correctness | import keeps markers/keys or reports them; export report never changes bytes | pass |
| V Test-first | the four named tests are written first and fail before the change | pass |
| VI Honest claims | report lines describe exactly what the writer changed | pass |
| VII Privacy, provenance, MIT | reports hold track names, ticks, keys only; no paths in MCP results | pass |

Post-design re-check: unchanged (pass).

## Design

### (A) Import: markers to sections (`src/midi/smf.cpp`, `smfToComposition`)

- Pass 1 collects every FF 06 of every track as (tick, track, text), ordered by tick then track.
- Song end tick = the largest event tick of the file (End Of Track included); song end bar = the bar holding it, rounded
  up (`tickToBar`; a tick inside a bar counts the whole bar).
- Each marker: empty text -> `import.marker_unused`; start bar = `tickToBar(tick).bar`, plus one when `tickInBar != 0`
  (then `import.marker_misaligned`); a start bar at or after the song end bar -> `import.marker_unused`; a bar already
  used by an earlier kept marker: same text -> merged silently, other text -> `import.marker_unused`.
- Kept markers become `Section{label=text, type=label without trailing digits (empty -> label), startBar, bars}`;
  bars = next kept start - start, the last one song end bar - start (at least 1). energy/tension keep their defaults.
- Every `import.marker_unused` increments `droppedMeta`. Pass 2 keeps skipping 0x06 (handled in pass 1).
- Sections are applied after the meters are set (bar arithmetic needs the final time map).

### (B) Import: keys from any track (`src/midi/smf.cpp`)

- Pass 1 collects every FF 59 (tick, track, sf, mi) and every `mg:key` text (tick, track, parsed key) of every track.
- Malformed (data size != 2, |sf| > 7, mi not 0/1) -> `import.key_unsupported`, ignored.
- A signature is resolved to the exact key of an `mg:key` text on the same track and tick when the text agrees with
  the V3 written signature of that key (`v3KeySignature`); a text without an agreeing signature on its track and tick
  -> `import.key_text_ignored` (the existing code, now for every tick and track).
- Same tick, different keys: the lowest track index wins, `import.key_conflict` names kept and ignored key. Identical
  keys merge silently.
- Tick 0 -> `c.key`, `keyDeclared = true`. Ticks > 0 -> key change at `tickToBar(tick).bar` (+1 and
  `import.key_misaligned` when inside a bar). Two key changes on the same bar: the later tick wins, the other gets
  `import.key_conflict`. A key change moved to bar 0 (impossible: bar 0 needs tick 0) does not occur.
- No signature at all -> nothing changes: default key, `keyDeclared = false`, no key change (FR-008, the chore's rule).

### (C) One export report (`include/midigenesis/export/package.h`, `src/export/package.cpp`)

```text
std::vector<std::string> midiExportReportLines(const midi::SmfExportReport&);   // FR-010 lines, no header
Json midiExportReportJson(const midi::SmfExportReport&);   // {"lines":[...],"rewrites":n,"key_approximations":m}
void printMidiExportReport(std::ostream&, const std::string& target, const midi::SmfExportReport&);  // header + lines; nothing when empty
```

Lines: `midi_rewritten: <SmfExportReport::describe() line>` per rewrite; `midi_key_approximated: <keyApproxDetail>`
per key approximation (the bundle's export_report.json detail text, same function); then `export_drop: <kind>=<n>`
for `key_change` and `same_pitch_overlap` in name order when non-zero (the bundle's counts for the same items). Header:
`export_report: <target> items=<rewrites+keyApprox>`.

### (D) Paths

| Path | File | Change |
|---|---|---|
| `midigenesis_ws export --format mid` | src/cli_ws/ws_cli.cpp `cmdExport` | report into `compositionToSmf(score, V3, &rep)`; print to `c.err` after a successful write; `--json` gets `export_report` (mid only) |
| `midigenesis generate --out` | src/cli/main.cpp `cmdGenerate` | report; print to `std::cerr` after the write |
| `midigenesis midi-export` | src/export/production_midi.cpp + src/cli/main.cpp | `ProductionSmf`/`ProductionResult` carry `midiReport` of the song file; the CLI prints it |
| `midigenesis mgl compile --out` | src/cli/mgl_cli.cpp `cmdCompile` | report; print to `std::cerr` after the write |
| `midigenesis_ws album export` | src/composer/album.cpp + src/cli_ws/ws_cli.cpp | `ExportFile` gets `midiReport`; the CLI prints one block per .mid file after the folder is in place |
| MCP `export.midi` | src/mcp/export_tools.cpp | `export_report` result field + output schema (required) |
| MCP `song.export` | src/mcp/song_workspace_tools.cpp | `export_report` result field + output schema (required) |

Target names in headers: the file name the user gave (`--out` value for single files; the album file name; the song
file name `<name>.mid` for midi-export).

### (E) Goldens (MG-651 rules)

`export.midi` output schema changes, so `tests/fixtures/mcp/interop/tools.catalog.txt` is re-pinned with
`python -I scripts/update_goldens.py --class mcp --reason "MG-830: export_report field in export.midi"` on a clean,
freshly built tree; the commit carries the trailer `Re-pin-cause: MG-830`. `docs/mcp/tool-catalog.md` is regenerated
if `mcp.tool_catalog_current` requires it. No MIDI byte golden changes (Q2); a changed MIDI pin would be a new version
with a reason.

### (F) Tests and fixtures (`tests/r6/midi_fidelity/`, `tests/fixtures/r6/midi_fidelity/`)

- `smf_import_markers_check.cpp` -> `core.r6_smf_import_markers`: composed song (generator compose, 4+ sections)
  export V3 -> import -> labels/start/bars equal; hand-built SMF bytes: misaligned marker, empty marker, two markers in
  one bar (different text), duplicate same text on two tracks, marker after the end, file without markers.
- `smf_import_key_changes_check.cpp` -> `core.r6_smf_import_key_changes`: hand-built SMF bytes: C major at 0 + D
  major at bar 5; Eb minor on track 2 only; G vs A major at tick 0 on tracks 0/2; off-bar key; no key; bad sf; and a
  D major song with an E dorian key change at bar 9 exported V3 and imported.
- `mcp_export_report_check.cpp` -> `unit.r6_mcp_export_report`: export.midi on the overlap fixture plan and the clean
  plan as MGL projects of the session root (MCP workspace sessions list `.mgl` files only), song.export on the compiled
  overlap fixture, the hand-made RP-178 overlap score (notes 60 at 0-480 and 240-720, D dorian) and a clean C-major
  score; `export_report` equals `midiExportReportJson` of the core; the clean cases return empty lines; outputs conform
  to the declared schema.
- `tests/cmake/r6_export_report_every_path.cmake` -> `cli.r6_export_report_every_path`: the overlap fixture plan
  `tests/fixtures/r6/midi_fidelity/overlap_lydian.mgl` (A lydian, PAD pad_evolving_sparse, seed 1: exactly one
  same-pitch rewrite and one key approximation) through mgl compile (--project), midi-export of that project, ws import
  of that project + ws export (text and --json), album add-track of the plan + album export
  (`tests/fixtures/r6/midi_fidelity/album.json`); every path's `midi_rewritten:`/`midi_key_approximated:`/`export_drop:`
  lines are equal and non-empty. generate --out (progressive_trance seed 104, key A:lydian, --project) prints a
  non-empty report equal to midi-export of its own project. A clean export (`tests/fixtures/r6/midi_fidelity/clean_major.mgl`, C major, no overlaps) prints no
  report line and its bytes equal the SMF export version 3 sha256 pinned from main fed79d96; a refused export (target exists) prints none and keeps its exit code.

Evidence: `.autonomy/evidence/MG-830/midi-fidelity.md` (commands, exit codes, log sha256, revision).

## Project Structure

### Documentation (this feature)

```text
specs/830-mg-830-midi-fidelity-markers-key-changes-and-one-export/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/export-report.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/package.h        # report helpers (C)
include/midigenesis/export/production_midi.h # midiReport fields
include/midigenesis/composer/album.h        # ExportFile::midiReport
src/midi/smf.cpp                            # (A), (B)
src/export/package.cpp, production_midi.cpp # (C), midi-export report
src/composer/album.cpp                      # album report
src/cli/main.cpp, src/cli/mgl_cli.cpp       # legacy CLI paths
src/cli_ws/ws_cli.cpp                       # ws export, album export
src/mcp/export_tools.cpp, song_workspace_tools.cpp
tests/r6/midi_fidelity/*.cpp, tests/cmake/r6_export_report_every_path.cmake
tests/fixtures/r6/midi_fidelity/overlap_lydian.mgl, clean_major.mgl, album.json
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt, tests/mcp/CMakeLists.txt
```

**Structure Decision**: existing single-repository layout; new tests under `tests/r6/midi_fidelity/` registered in the
per-area lists (core, cli, mcp).

## Assumptions

- The "RP-178 overlap fixture" for the CLI paths is the compiled plan `overlap_lydian.mgl` (MGL refuses hand-written
  same-pitch overlaps with `mgl.patch.overlap`, so a plan whose engine produces one overlap is used); the hand-made
  RP-178 overlap score (60 at 0-480 and 240-720, D dorian) is used in the MCP and core tests, where a score can be built
  directly.
- `generate` cannot read a song, so its report is checked against midi-export of the project it saves.
- Imported section type = label without trailing digits (the generator's `baseType` rule); energy/tension defaults.
- A marker or key inside a bar moves to the next bar line (same rule as meters on import).
- Studio CLI `snapshot --out` and legacy `pipeline --out` / `preview --out` keep their output (Known issues).
- Default seed of `mgl compile` and `album add-track` is 1, so both produce the same song from the plan.

## Known issues

- Section gaps are not representable by start markers; an imported song closes gaps into the preceding section.
- Studio CLI `snapshot --out FILE.mid`, `pipeline --out` and `preview --out` do not print the report yet (outside the
  six paths named by R6-254); a follow-up id can add them with the same helper.

- The CLI test exports a one-track album; one report block per .mid file for several tracks is covered by code review
  only (same loop).

## Complexity Tracking

None.
