# Implementation Plan: MG-579 Release and packaging docs

**Branch**: `579-mg-579-release-and-packaging-docs` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/579-mg-579-release-and-packaging-docs/spec.md`

## Summary

A new release and packaging document `docs/release/packaging.md` (package build, layout, executables, Qt modules in
three groups, runtime files, never-shipped items, legal holds OD-1..OD-5, known gaps, owner-only clean-VM and device
checks, pre-release re-check commands, publication hold). README corrected (research preview, actual Round 3 status,
release hold, REAPER observed, CI pointer, Round 3 guide and release links). Short Round 3 amendments in
`docs/licenses/packaging-review.md` and `review-register.md` (optional OpenGL modules) and `docs/guides/build.md`
(modules, package pointer). A checker `scripts/release_docs_check.py` with `--self-test`, registered as
`governance.release_docs` and `governance.release_docs_negative`. Sources S970 (Qt Windows deployment), S971 (Microsoft:
redistributing Visual C++ files), S972 (Windows Sandbox).

## Technical Context

**Language/Version**: Python 3.10+ standard library; Markdown
**Primary Dependencies**: none new
**Storage**: reads README.md, docs/release/packaging.md, cmake/MidiGenesisQt.cmake, src/gui/CMakeLists.txt, tests/CMakeLists.txt, .autonomy/ledger.json, scripts/owner/*.ps1
**Testing**: CTest governance tests; self-test with planted defects in temp folders
**Target Platform**: Windows x64
**Project Type**: documentation + governance tooling
**Performance Goals**: checker under one second
**Constraints**: no network; no package rebuild; no publication; no CMake install change
**Scale/Scope**: 2 documents rewritten or added, 3 amended

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass: documents the existing MSVC/Qt 6 package; no build change |
| III Optional integrations | pass: optional assets stay user-installed and not shipped |
| V Evidence-backed delivery | pass: checker test-first with a red phase |
| VI Honest claims | pass: clean-VM/device claims only with ledger real evidence; no publication claim |
| VII Licenses | pass: LGPL written offer (OD-1), VC++ (OD-2), open OD-3 restated; MIT preserved |

Post-design re-check: no violations.

## Design

- Qt module truth (FR-002): parse `set(MG_QT_COMPONENTS ...)` in `cmake/MidiGenesisQt.cmake` (Test -> test-only, the
  rest shipped), `find_package(Qt6 QUIET COMPONENTS ...)` in `src/gui/CMakeLists.txt` (optional) and in
  `tests/CMakeLists.txt` (test-only). The document has a table with rows `| Qt6::<Module> | shipped/optional/test-only | ...`;
  the checker compares sets per group.
- Owner decisions (FR-004): required phrases per OD in packaging.md: OD-1 "written offer" and "issue" with the
  repository URL; OD-2 "verify, then ship"; OD-3 "open"; OD-4 "hold"; OD-5 "tested example". No `@` e-mail pattern.
- Owner checks (FR-005): section `## Owner-only checks`; each table row names a script path that must exist or the word
  "procedure"; the clean-VM row must reference `scripts/owner/hyperv-clean-vm.ps1`; every row state must be
  `owner-pending` unless the ledger sub-gate state is pass.
- Forbidden claims (FR-008) in README and packaging.md: "release is available", "download the release", "published
  release", "clean machine verified", "clean VM passed" and similar regexes, allowed only if the ledger sub-gate is pass.
- README rules (FR-006): required "research preview", "HOLD"/"on hold", links to `docs/release/packaging.md`,
  `docs/release/release-readiness.md`, Round 3 guides (quickstart, professional, ai-composer, privacy-security,
  workspace-format, developer-architecture); forbidden stale "Studio 2.0 is planned", "not implemented", "Never
  observed" (while MG-104 real validation is pass).
- Exit 0 OK, 1 violations, 2 missing input. `--self-test` runs planted-defect cases on temp copies.

## Project Structure

```text
docs/release/packaging.md                        release and packaging document (new)
README.md                                        corrected status, links
docs/guides/build.md                             module list and package pointer
docs/licenses/packaging-review.md, review-register.md  Round 3 amendment (optional OpenGL modules)
scripts/release_docs_check.py                    checker + --self-test
tests/CMakeLists.txt                             governance.release_docs, governance.release_docs_negative
docs/round3/research/mg-579-release-and-packaging-docs.md, docs/research/sources.json, source-register.md, research-review.md
.autonomy/evidence/MG-579/                       red phase, checker logs
```

## Complexity Tracking

None.
