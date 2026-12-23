# Implementation Plan: The import tells the musician what it did, in numbers and places

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Six acceptance lines (AC-1, 2, 3, 5, 6, 7; AC-4 and AC-8 merged into AC-2). Two are held by existing behaviour and need only their test (AC-3
tempo, MG-879; AC-7 bass by register plus the key estimate's bass weight). Four need product changes: a zip refusal in `midigenesis_ws import`, a
report by kind, a notation note with the estimate, and numbers in five limit messages. Over 3 h, so it is split into three parts (below).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (Qt-free): src/midi, src/workspace, src/export, src/core, src/analysis; Qt CLI
src/cli_ws | **Storage**: none changed | **Testing**: CTest; core slots in tests/core_standalone/song_open_check.cpp, a Qt CLI test for the zip and
report output; names `backlog.cap_0222.ac0N_...` from the ledger
**Target Platform**: Windows x64, Linux, macOS CI | **Project Type**: desktop app plus CLI | **Performance Goals**: report building linear in events
**Constraints**: offline; song bytes unchanged; existing message parity tests (tests/core/util/file_io_check.cpp:324-331 pin "file exceeds size
limit" for `readText`) stay green | **Scale/Scope**: about 9 source files, 2 test files, 2 registrations

## Code read

- src/cli_ws/ws_cli.cpp:991-1100 `cmdImport`: format from `--format` or extension (1005-1008, `ws.import.format` exit 2) before anything is read;
  sources read before the target folder is created (1027-1041); `--json` prints `dropped` (where, what) and `warnings` (strings).
- src/workspace/legacy_import.cpp:119-126 `legacyFormatForPath`; 146-168 `readLegacyMidiBytes`: `dropped` gets SysEx and meta as one count each
  (151-152), unmatched note-offs, lenient losses, dangling notes; other warning codes summed `code xN` (158-166); 180-182 project read with
  `kMaxProjectFileBytes`.
- src/midi/smf.cpp:886-889 `import.meta_unsupported` per event with type in the message; 892-894 `import.sysex_dropped` per event; 905-917
  unmatched note-off and zero-length per event; 931-937 controller, bend, pressure events kept as controls; 714-721 `import.tempo_out_of_range`
  with value and tick (MG-879); 38 `overLimit(what, actual, limit, unit)`.
- src/midi/song_open.cpp:100-113 bass by register note `kBassFromRegister`; 150-157 the estimate (MG-1602).
- src/analysis/key_estimate.cpp:93 `w = t.role == TrackRole::Bass ? o.bassWeight : 1.0`.
- Limits without numbers: src/export/audio.cpp:60 and src/export/fluidsynth.cpp:339 `audio.too_long` "render exceeds maximum duration";
  src/core/validate.cpp:135 `score.too_many_events` "event count N exceeds limit"; src/export/musicxml_import.cpp:64 ("larger than 64 MB", no
  actual), 191 ("too many elements"), 380 (bars, no actual); project `io.too_large` from src/core/project.cpp:149 "file exceeds size limit".
- src/export/musicxml_import.cpp:893 `musicxml.compressed` for `.mxl` (PK header) already actionable.

## Design

**Part A (AC-1, AC-3, AC-6), about 2.5 h**
1. ws_cli.cpp `cmdImport`, before the format check: read the first 4 bytes of the positional file; `PK\x03\x04` refuses
   `{"ws.import.zip", "'<file>' is a zip archive, which is not imported; unzip it and import each .mid, .musicxml, .mgproj or .mgl file (a .mgarchive
   opens with midigenesis_ws restore); nothing was created"}` with exit 2. The target is never touched.
2. Limit messages: audio.cpp:60 and fluidsynth.cpp:339 "render lasts <s> seconds, limit <max> seconds"; validate.cpp:135 add ", limit <max>
   events"; musicxml_import.cpp:64 "the score is <n> bytes, limit 67108864 bytes", 191 "the score has more than 2000000 elements, limit 2000000
   elements" (the count stops at the limit, so the actual value is "more than"), 380 "the score has more than <max> bars, limit <max> bars";
   legacy_import.cpp project branch: an `io.too_large` error is re-worded "the project file is <size> bytes, limit <max> bytes" (size from the file
   system). `readText` itself keeps its message (parity test).
3. AC-3: no change; test only.

**Part B (AC-2, AC-4, AC-8), about 3 h**
1. smf.cpp:888: set `value = std::to_string(metaType)` on `import.meta_unsupported` (the message is unchanged).
2. legacy_import.h: `struct ImportKind { std::string kind; int kept = 0, folded = 0, dropped = 0; std::vector<std::pair<int, Tick>> places; };`
   and `std::vector<ImportKind> kinds;` in `LegacyRead` (not stored; read output only).
3. legacy_import.cpp `readLegacyMidiBytes`: build kinds in a fixed order: `controller` (kept = ControlChange controls), `controller_duplicate`
   (kept = controls equal to the previous one of the channel in tick, number and value), `pitch_bend`, `channel_pressure`, `poly_pressure`,
   `program_change` (kept), `sysex`, `meta_<type>` per type, `unmatched_note_off`, `zero_length_note` (kept, place listed), `dangling_note_on`
   (closed: kept, place listed); dropped places from the per-event warnings (track 0-based stored, printed 1-based); only kinds with a count > 0.
4. ws_cli.cpp: text lines `import report: <kind>: kept K, folded F, dropped D` plus `  dropped at track N tick T` (at most 20, then
   `  and N more`) on stderr after the existing warnings; `--json` field `import_report` (array of {kind, kept, folded, dropped, places:[{track,
   tick}]}, places capped at 20 plus `more`).

**Part C (AC-5, AC-7), about 2 h**
1. song_open.cpp inside `if (options.estimate)`: a note `import.notation_inferred` "key <K> (<from the file|estimated from the notes>), meter
   <N/D> (<from the file|default, the file names none>), spelling <sharps|flats> (from the key)", with key from `c.key` when `keyDeclared` else
   `analysis::estimateKeyWith(song)`, spelling from the key's signature sign (C major and A minor: sharps). Added to `isOpenNote` (so the studio and
   the CLI print it). The song's key fields are not changed.
2. AC-7: no product change; test only (song_open bass by register plus `estimateKeyWith` with role Bass against Other).

The song made by any import is unchanged in all parts (FR-003, FR-008).

## Constitution Check

- Qt-free core: parts A2, B1-B3 and C are mg_core; A1 and B4 are src/cli_ws (Qt CLI). PASS. Stored projects replay unchanged; `kinds` is not stored.
  PASS. Offline; no provider, no spend; no metric registry rows (the report is not a metric). PASS. Post-design: PASS.

## Project Structure

```text
src/cli_ws/ws_cli.cpp                          # A1 zip refusal; B4 report output
src/export/audio.cpp, src/export/fluidsynth.cpp, src/core/validate.cpp, src/export/musicxml_import.cpp   # A2
src/workspace/legacy_import.cpp, include/midigenesis/workspace/legacy_import.h                          # A2 project limit; B2-B3
src/midi/smf.cpp                               # B1
src/midi/song_open.cpp, include/midigenesis/midi/song_open.h                                            # C1
tests/core_standalone/song_open_check.cpp      # slots ac03_tempo, ac05_notation, ac06_limits, ac07_bass_key, ac02_kinds
tests/workspace_import.cmake                   # core registrations
tests/workspace_qt/test_ws_cli_import_report.cpp, tests/workspace_cli.cmake                               # ac01 zip, ac02 CLI output
docs/cli/README.md                             # ws.import.zip, import report, notation note
```

## Splits

- MG-1607 part A (AC-1, AC-3, AC-6), part B (AC-2/4/8), part C (AC-5, AC-7): disjoint enough to run in order on one branch, one part per day slot;
  B depends on nothing in A; C depends on nothing in A or B. Studio display of the report and of the notation note: split to the studio window slot.

## Complexity Tracking

None beyond the split.
