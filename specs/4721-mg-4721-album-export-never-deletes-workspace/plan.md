# Implementation Plan: Album export never deletes the workspace or a folder it did not create

**Branch**: `spec/high-4720-4721` (feature folder `specs/4721-mg-4721-album-export-never-deletes-workspace`) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4721-mg-4721-album-export-never-deletes-workspace/spec.md`

## Summary

`midigenesis_ws album export --overwrite` can delete the workspace (a target that holds DIR passes the inside check,
`src/cli_ws/ws_cli.cpp:681-695, 2003`, and the old target is removed with `fs::remove_all`, `:2288`) and always deletes a
pre-existing `<target>.mgold` (`:2274-2275`). `studio listen packet` deletes a pre-existing `<key-dir>/staging`
(`src/cli/studio/studio_listen.cpp:586-587, 669`). The fix: one both-ways containment check (target is DIR, inside DIR, or
holds DIR) on the shared `mg::isInsideDir` with a case rule that never compares case on Windows; run-owned folders under
fresh random names claimed exclusively; removal only of run-owned folders; restoring the old target on failure; planted
tests that hash the workspace before and after. After the outside judge J4721 (clarifications 2026-12-25): a folder
identity check (`fs::equivalent` both ways: T with DIR and every folder above DIR, and T and every folder above T with DIR,
the latter added after the re-check J4721b N1) beside the path-part check, again just before
the set-aside copy is removed; a normalized target (trailing separator removed, a drive root refused); a failed final
removal names what is left; the set-aside name is fresh and checked absent, not claimed exclusively.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux, Apple Clang on macOS)

**Primary Dependencies**: `std::filesystem`; `include/midigenesis/core/paths.h` (header-only, Qt-free); no new dependency

**Storage**: files and folders only (the album bundle folder, the listen key folder); the workspace store is read only

**Testing**: CTest: `workspace.album_cli` (`tests/scripts/album_cli_check.cpp`, `tests/workspace_cli.cmake:63-76`, run
through the real `midigenesis_ws`), `listen.cli_packet` (`tests/cli/studio/listen/listen.cmake:16-20`,
`tests/cli/studio/listen/listen_cli.cmake`), plus `workspace.ws_cli_process` and the CLI suite as touched-area tests

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (development)

**Project Type**: CLI programs (`midigenesis_ws`, `midigenesis_studio_core`) over the Qt-free core

**Performance Goals**: no measurable change; the containment check reads a few path parts, at most one folder listing per
path for the case answer (`mg::detail::caseAnswerAt`), and asks `fs::equivalent` once per folder up both ancestor chains
(the identity walk); the overwrite check (FR-013) hashes each file of the old export once, twice in all (before and just
before T is set aside)

**Constraints**: refuse before opening anything; never remove a folder not created by this run; Windows outputs and the
album bundle bytes unchanged; Qt-free core

**Scale/Scope**: 3 source files (`src/cli_ws/ws_cli.cpp`, `src/cli/studio/studio_listen.cpp`, optionally
`include/midigenesis/core/paths.h` for the shared helper), 2 test files

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | No toolchain change; the case rule keeps Windows behaviour (case ignored) and uses the drive's own rule elsewhere | Pass |
| II Offline deterministic core | Helper stays header-only in `paths.h` (std::filesystem only); no Qt, no network; album bundle bytes unchanged | Pass |
| III Modular engines | Change stays in the CLI modules and the shared path header | Pass |
| IV Verified MIDI correctness | "Saves and exports are atomic" is kept and strengthened: no partial album, nothing of the person's removed | Pass |
| V Proportionate verification | Planted tests through the real binaries, targeted CTest runs; what ran is stated in the converge report | Pass |
| VI Honest quality | No claims beyond the tests | Pass |
| VII Provenance/privacy | No logs of paths beyond what the commands already print | Pass |
| Workflow | MG id with full Spec Kit folder; owner wording marked | Pass |

No violations; Complexity Tracking is empty.

## Project Structure

### Documentation (this feature)

```text
specs/4721-mg-4721-album-export-never-deletes-workspace/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── album-export-target.md
│   └── listen-staging.md
├── checklists/
└── tasks.md            # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/core/paths.h     # + overlapsDir(a, b): a is b, inside b, or holds b (case rule: never stricter than the drive);
                                      # + holdsByIdentity(t, dir): by fs::equivalent, t is DIR or above it, or t or a folder above t is DIR
src/cli_ws/ws_cli.cpp                 # insideDir (681-695) -> the shared check; album export replace (2257-2288);
                                      # export (754) and candidate export (1402) use the same check
src/cli/studio/studio_listen.cpp      # staging folder (586-587, 669): fresh exclusive name, removed only when run-owned
tests/scripts/album_cli_check.cpp     # ALB-047..ALB-062 planted cases with workspace hashes (056 candidate export holder,
                                      # 057 failed final removal, 058 link target)
tests/cli/studio/listen/listen_cli.cmake  # PART=packet: planted <key-dir>/staging/marker.txt survives
```

**Structure Decision**: existing modules only. The containment helper goes into the existing shared header
`include/midigenesis/core/paths.h` next to `isInsideDir` (it is reused by `midigenesis_ws`; the studio's own checks are not
changed, see research R5).

## Phase 0 and Phase 1 outputs

- [research.md](research.md): decisions R1-R6.
- [data-model.md](data-model.md): run-owned folders and their lifecycle.
- [contracts/album-export-target.md](contracts/album-export-target.md): refusals, codes, owner wording, replace steps.
- [contracts/listen-staging.md](contracts/listen-staging.md): staging folder contract.
- [quickstart.md](quickstart.md): planted validation runs.

## Post-design Constitution Check

Re-checked after Phase 1: unchanged, all pass. The new refusal and notice texts are marked owner wording in the contract.

## Owner decisions and defaults

- OD-4721-1 (reversible lead default, outside spec review 2026-12-25): the studio's exact-case inside-project checks are out
  of scope; follow-up note in spec.md Assumptions.
- Owner wording: every new refusal and notice text in contracts/album-export-target.md is marked; the owner may reword
  them without a new id (FR-008). New with J4721: the drive-root refusal.
- J4721 lead defaults (reversible, spec.md Clarifications "outside judge J4721"): B1 identity check and re-check, B2
  "names what is left", H3 three-way case answer, M4 T itself may be replaced, M5 set-aside name not exclusive (risk
  stated), M6 normalized target. Research re-checks the reopened checklist items.
- J4721b lead defaults (reversible, spec.md Clarifications "outside judge re-check J4721b"): N1 identity walk upward from T
  (also in the re-check and in export/candidate export), N2 wording, N3 best-effort pre-check, ALB-059 through
  `\\localhost\<drive>$`, ALB-061 second path inside DIR, ALB-062 drive root; coverage-only rows named in research R6.

## Complexity Tracking

None.

## Revision after Music's review and research's re-check J4721c (2026-12-25)

- FR-013 (lead decision, replaces M4): `--overwrite` replaces only an unchanged earlier export; research R8, contract rows and
  steps 0 and 2a. FR-014: the replace step checks `--overwrite` again; research R9. Owner wording added: the "not an unchanged
  export" and "no readable manifest" refusals, and the listen "no free name" text (contracts).
- ALB-057 write-protects T itself; ALB-063..ALB-068 cover FR-013/FR-014 (quickstart). The test-only pause
  `MG_TEST_ALBUM_EXPORT_GATE` is read only when set (research R9).

## Revision after the Mac run at 7d4177fc14 (J4721d, 2026-12-25)

- FR-015: the set-aside copy is removed through a new platform-seam call (research R11): declared in
  `include/midigenesis/core/platform.h`, built in `src/platform/platform_windows.cpp` (marks for deletion, cleared on any
  failure) and `src/platform/platform_posix.cpp` (flags check, stop-and-name). `src/cli_ws/ws_cli.cpp` drops
  `looksRemovable` and `removeTree(old)` for that call and reports `old_files_removed`. mg_core stays Qt-free; the seam
  uses only the operating system's own calls. Platform constants use `if constexpr` or the existing per-platform sources.
- FR-013: a top-level `.DS_Store` is skipped (research R12). New owner wording: the part-removed notice (contracts).
- Tests ALB-069..ALB-072 in `tests/scripts/album_cli_check.cpp` (quickstart); ALB-071 runs on the Mac with ALB-057.
- Research J.md: the stop between the two moves and leftover set-aside copies go to MG-4458 (its own spec folder, next on
  this branch), then MG-4478 (`studio album export`).
