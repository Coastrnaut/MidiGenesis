# Implementation Plan: Export reproducibility and fidelity guards (MG-2113)

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Five independent guards on exported files. The total is about 9 h, so the item is split into five parts (proposed ids
MG-2113a..e, one acceptance each, allocated by the lead); this one spec folder holds all five, and each part's tasks are one
user-story phase in tasks.md.

| Part | AC | Size | Files |
|---|---|---|---|
| MG-2113a | AC-1 export hash golden | ~1.5 h | new tests/core_standalone/export_hash_table_check.cpp, tests/fixtures/portable_math/export_hash_v1.tsv |
| MG-2113b | AC-2 measure length check | ~1.5 h | src/export/package.cpp |
| MG-2113c | AC-3 HOLD ACROSS SECTIONS | ~2.5 h | src/mgl/{parser,ast_json,format,direction_effects,compiler}.cpp, include/midigenesis/mgl/ast.h, docs/guides MGL reference |
| MG-2113d | AC-4 clock-free studio export | ~2 h | include/midigenesis/workspace/archive.h, src/workspace/archive.cpp, src/cli/studio/studio_album_export.cpp |
| MG-2113e | AC-5 bundle listing | ~1.5 h | include/midigenesis/export/package.h, src/export/package.cpp |

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); all parts Qt-free (mg_core and the studio CLI library).
**Primary Dependencies**: none new.
**Storage**: archives (.mgarchive), bundles, MGL documents (new optional statement).
**Testing**: Qt-free check programs; three-platform CI runs part a's table.
**Target Platform**: Windows x64 (record), Linux, macOS.
**Constraints**: stored songs, MGL documents and projects replay unchanged; no MIDI golden changes in the default routes; no
provider calls; no metric rows.

## Constitution Check

- Qt-free core and offline: PASS (no Qt, no network).
- Historical fixtures: part c is opt-in (absent statement = today); part d changes studio archive bytes only (archives are
  already marked not reproducible, and no committed golden holds a studio archive); part b adds findings only where a score is
  wrong, and every committed test that asserts an empty structure list must stay empty (T-check in tasks). PASS.
- Linux/macOS seams: part a is the cross-platform proof itself. PASS.

## Design

### a. Export hash golden (AC-1)

Follow tests/core_standalone/note_table_check.cpp (MG-3786): a versioned TSV, `--write TABLE REASON` refuses to replace an
existing file. Rows: route x input x seed -> bytes, sha256 for (1) `midi::writeSmf(compositionToSmf(composeSong(preset, seed)))`
for the first two presets of the preset list (sorted by id), the second with `meterNumerator = 3` so a metre other than 4/4
is covered, seeds 1 and 2; the preset ids are written into the table rows; (2) the full-song file of
`exportProductionMidi` for the same songs; (3) the bytes `studio export --format mid` writes for a fixture project (in process
through the studio library, as tests/cli/studio/export/export_take_check.cpp does). The MGL song rows stay in MG-3786's table.
Test `backlog.cap_0498.ac01_smf_hash_cross_platform_golden` in tests/core/CMakeLists.txt next to note_table_check (links
mg_studio_cli mg_core). Planted fault `one-byte-hash` (a row altered in a copy of the table; must fail and name the row).

### b. Measure length check (AC-2)

In `checkMusicXmlStructure` (src/export/package.cpp:724), track per part `divisions` and the `<time>` in force (beats,
beat-type, starting with none); per `<measure>`, a cursor per measure that `<note>` (not `<chord/>`, not `<grace/>`) and
`<forward>` add to and `<backup>` subtract from, keeping the maximum. At `</measure>`, when a time is in force, `implicit="yes"`
is absent and the maximum differs from `beats * 4 * divisions / beat-type`, add
"part <id> measure <n>: length <x> divisions, <b>/<t> needs <y>". The function stays a list of strings; callers already list it
(package.cpp:1240 `musicxmlStructureIssues`, :1474, export_tools.cpp:191). Test
`backlog.cap_0498.ac02_musicxml_measure_duration_check`: hand-written 4/4 -> 3/4 score with measure 5 of four beats (1
finding), an implicit pickup (0), and toMusicXml of the six test songs used by tests/core_standalone/musicxml_fidelity_check.cpp
(0). Planted fault `first-time-only` (the check run with the first time signature for all measures; must report the
after-change measures).

### c. HOLD ACROSS SECTIONS (AC-3)

Follow ARRANGE ENERGY (MG-3756): `Document::holdAcrossSections` (include/midigenesis/mgl/ast.h); parser line (parser.cpp
~361) `HOLD ACROSS SECTIONS`; JSON `"hold": "across_sections"` (ast_json.cpp ~418 read, ~801 write); format line (format.cpp
~39); direction effect "hold_across_sections" (direction_effects.cpp ~48). Compiler (compiler.cpp ~774): when set, a note
starting inside its section and ending after `s1` keeps its length (counted `held`, not `clipped`); after all cells are
placed, a pass per track trims each held note to the next onset of the same pitch on that track and to the song end. A new
note `mgl.compile.held` ("<n> engine notes were held past their section end") beside `mgl.compile.clipped`, registered in
src/mgl/diagnostic_registry.cpp. Documents without the statement compile byte-identically. Test
`backlog.cap_0498.ac03_hold_note_across_section_boundary`: a two-section MGL with a pad engine whose last chord crosses the
boundary; with the statement the clipped count drops and the held note's length equals the engine's; without it the SMF
bytes equal a hash recorded before the change. Planted fault `cut-at-boundary` (the held count forced to 0 by compiling
without the statement and comparing with the held verdict; must fail).

### d. Clock-free studio export (AC-4)

`ArchiveRequest` (include/midigenesis/workspace/archive.h:90) gains `bool reproducible = false;` (studio sets true). With it,
`exportArchive` (src/workspace/archive.cpp ~342-392) takes `now` = the newest `RevisionRecord::createdAt` in the workspace (the
project identity's `createdAt` when none), the staging and partial names stay random (they never reach the archive bytes),
the backup is created with `BackupRequest::name` = "archive-" + first 16 hex of sha256 of the sorted source list instead of
`backupFolderName(now, random)`, and `m.archiveId` is the same derived value. src/cli/studio/studio_album_export.cpp ~446
sets `request.reproducible = true`, and ~471 writes `"reproducible": true` for every format. Other formats already take no
clock (checked by the test). Test `backlog.cap_0498.ac04_deterministic_export_no_wall_clock`: in process, every studio format
exported twice into two folders with Host clocks a day apart and different id seeds; all files byte-identical; the archive opens
and imports. Planted fault `wall-clock-planted` (a copy of one output with a date string inserted; the comparison must fail and
name the file).

### e. Bundle listing (AC-5)

`struct BundleListing { std::vector<std::pair<std::string, std::string>> files; std::vector<std::pair<std::string, std::string>>
leftOut; }; Result<BundleListing> listBundle(const std::string& dir);` and `std::vector<std::string> compareListings(a, b)` in
include/midigenesis/export/package.h. The listing walks the folder, sorts by relative path (forward slashes, byte order), and
leaves out only files a bundle never holds (none today; the list exists so a later exclusion is named with its reason). The
comparison lists "<path>: differs|only in first|only in second" plus each left-out file. Test
`backlog.cap_0498.ac05_bundle_listing_identical` (name to be confirmed by the lead; the ledger text is cut off): exportBundle twice
with renderAudio on (built-in renderer), listings equal and at least one .wav; a planted extra file is named. Planted fault
`extra-file`.

## Project Structure

See the part table. Goldens: none of the existing ones change; new fixture tests/fixtures/portable_math/export_hash_v1.tsv.
Generated docs: the MGL reference gains the statement (part c); the diagnostic registry docs gain `mgl.compile.held` if they
are generated from it.
