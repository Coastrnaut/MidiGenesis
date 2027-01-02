# Implementation Plan: Import reads each part's program from the whole file (program reading v2, MG-4724)

**Branch**: `spec/mg-4724-program-roles` (spec); build branch `feat/mg-4724-program-roles-v2` | **Date**: 2026-12-25
(revised after J4724) | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4724-mg-4724-import-program-in-force/spec.md`

## Summary

Add a third value to the import's role reading, `RoleReading::ProgramV2` ("program_v2"). Under it, `smfToComposition`
gathers, per (port, channel) other than channel 10, every program change in merged file order. In pass 2 each part with
notes takes the program in force at its own first note: the last change on its channel in its own file track at or
before that tick, else the last change on its (port, channel) in any track in merged order at or before that tick (later
wins at equal ticks). The unchanged `inferRole(channel, program)` gives its role. Channel 10 keeps its `program_v1`
program; a part without notes keeps its `program_v1` program, and a bass role inferred from it becomes `other` (a mark or
an empty lane's name role still wins), and a nameless part is named after its final role. The
`program_v1` and `names_v2` paths are not touched, including the register-guess warning text; the rule-naming warning
text exists only under `program_v2`. Callers choose the reading through `ImportOptions` / `OpenOptions`,
`analysis::openSongForAnalysis`, and `--role-reading program_v1|program_v2` on `midigenesis analyze` and
`midigenesis_ws import`. `program_v1` output is pinned from today's build before the change.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux, Apple Clang on macOS)

**Primary Dependencies**: none new; mg_core (src/midi), mg_analysis (`openSongForAnalysis`), the legacy CLI
(src/cli/main.cpp), midigenesis_ws (src/cli_ws/ws_cli.cpp, src/workspace/legacy_import.cpp)

**Storage**: N/A (the reading is not stored in songs, workspaces or history)

**Testing**: Qt-free core test program `mg_core_tests` (new `program_v2_check` beside `song_open_check` in
tests/core_standalone, registered where `song_open_check` is registered), one CLI CMake script test for the flag;
synthetic MIDI built in the test code only; pinned SHA-256 values of today's `program_v1` output

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application with Qt-free core library and command-line tools

**Performance Goals**: the v2 pre-pass is one linear scan plus a sort of the program-change events only; `program_v1`
does no extra work

**Constraints**: mg_core Qt-free; `program_v1` and `names_v2` byte-identical (song and full report, warning text
included); deterministic; no new defaults; the exported drum kit never changes

**Scale/Scope**: src/midi (smf.h, smf.cpp, song_open.h, song_open.cpp), src/analysis/metrics_batch, 2 CLI entry points,
1 new test program, 1 CLI test script, docs/cli/README.md lines for the flag

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | No platform code; same sources on all three platforms | Pass |
| II Offline, deterministic core | Pure function of the file bytes; total order on events; no Qt, no network | Pass |
| III Modular engines | Only src/midi gains the rule; analysis and CLIs pass an option through | Pass |
| IV Verified MIDI correctness | Planted synthetic files per cause, red without the fix; v1 pinned from today's build | Pass |
| V Proportionate verification | Focused + area tests; one-off smoke check named as a smoke check, not as evidence | Pass |
| VI Honest quality claims | The 183-song run is not presented as evidence for v2; CHART unchanged | Pass |
| VII Provenance | No dataset or song enters the repo; R261 list read in place; only hashes and counts committed | Pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/4724-mg-4724-import-program-in-force/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/role-reading-v2.md
├── checklists/requirements.md, checklists/reading.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/midi/smf.h          # RoleReading::ProgramV2, roleReadingName, parseRoleReading
src/midi/smf.cpp                        # v2 pre-pass (channel programs per port and channel) and its use in pass 2
include/midigenesis/midi/song_open.h    # OpenOptions::roleReading comment
src/midi/song_open.cpp                  # assignBassByRegister: v2-only warning text
include/midigenesis/analysis/metrics_batch.h, src/analysis/metrics_batch.cpp   # openSongForAnalysis(..., reading)
src/cli/main.cpp                        # analyze: --role-reading
src/cli_ws/ws_cli.cpp                   # import: --role-reading into OpenOptions
tests/core_standalone/program_v2_check.cpp   # new: pinned v1, planted causes, edges, warning
tests/cli/role_reading_flag.cmake       # new: the flag on both commands
docs/cli/README.md                      # the flag and the v2 warning text
```

**Structure Decision**: Everything lives in the existing modules; the rule is one helper in src/midi/smf.cpp used only
when `options.roleReading == RoleReading::ProgramV2`.

## Design

1. **Pin first**: before any product change, the new test program computes, for every planted file, SHA-256 of the
   exported canonical MIDI and of a canonical text of the whole `ImportReport` (warnings with code, text, track, tick;
   tracksWithoutProgram; sourceTracks; namedRoles; drumNamesOffChannel10) plus each part's role, program, channel and
   name, under `program_v1` and `names_v2`, on the unchanged base. The values are written into the test as constants and
   committed before the change, so v1 is compared with today, not with itself.
2. **Pre-pass (v2 only)**: compute each file track's port (first FF 21 with one data byte, else 0, as pass 2 does) and,
   per (port, channel byte != 9), the list of program changes as (tick, track index, event index, program) sorted in
   merged order. Known limit: a set-up track without FF 21 (port 0) sets nothing for tracks on port 1.
3. **Pass 2**: event handling unchanged. Per part also keep the part's first note tick (earliest note-on with velocity
   > 0) and the list of program changes on its channel in its own track. Under v2, for a part with notes on a channel
   other than 10: the own-track candidate is the last own change with tick <= first note tick; else the shared candidate
   is the last entry of the (port, channel) list with tick <= first note tick (a change at that tick counts whatever its
   order against the note-on); if one exists, set `tr.program` to it before the role is inferred (FR-007a: export then
   writes it as the channel's initial program). Under v2, for a part with no notes, a role inferred from its program
   that is bass becomes `other`; a role mark (checked first, as today) and the empty-lane name role (separate code path,
   MG-3581) are not affected. The part name for a nameless file track is computed from the final role (the naming line
   runs after the role is final; v1 order and result unchanged). `tracksWithoutProgram` under v2 skips a part that took
   a program.
4. **names_v2** keeps its v1 fallback; `program_v2` reads no names.
5. **roleReadingName** returns "program_v2"; `parseRoleReading` accepts "program_v1" and "program_v2" only.
6. **Warning**: `assignBassByRegister` receives the reading. Under `program_v1` and `names_v2` it pushes today's string
   unchanged (same expression); under `program_v2` the contract text. Code unchanged. `couldBeBass` unchanged, so a
   channel-10 part, timpani (47) and programs 112+ are never taken, now also when the program came from v2.
7. **CLI**: `analyze` adds valued option `role-reading` and passes the reading to `openSongForAnalysis`;
   `midigenesis_ws import` adds `role-reading` and sets `OpenOptions.roleReading`. A bad value exits with the usage code
   and the contract message, before anything is written.
8. **Smoke check** (quickstart, one-off): R261's 183 songs under both readings; roles from the import's per-part roles,
   not from analysis; committed `smoke.md` holds hashes, counts and differences only.

## Complexity Tracking

None. No constitution violation.
