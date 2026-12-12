# Implementation Plan: Reachable spec history read API (MG-1003)

**Branch**: `round8/mg-1000-1004-governance` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1003-mg-1003-reachable-spec-history-read-api/spec.md`

## Summary

Add a history reader to `mg_ledger`: `spec-history map|show|verify|audit` cite each feature's spec folder at an exact
reachable commit with per-file SHA-256 of the raw blob, read records back from Git without the working tree, verify
citations (ancestry, object presence, file presence, digest) and audit features that cannot be cited. Git runs only
locally with every network protocol disabled. Add `mg_repo_check spec-readers`, a static census of sources that name
`specs/`, against `tests/governance/r8/spec_readers.json` (`complete: false` until MG-1006's dynamic trace). CMake
drivers build disposable repositories for AC01 (mapping and read), AC02 (squash negative control), AC03 (shallow clone)
and AC05 (missing metadata).

## Technical Context

**Language/Version**: C++20 (portable standard library only; mg_ledger_lib and mg_repo_check), CMake 3.29 scripts for
the drivers.
**Primary Dependencies**: Git CLI through `mgledger::runGit` (platform seam `mg_platform`); existing ledger JSON
(`json.h`), `sha256.h`.
**Storage**: citation file JSON `mg.r8.spec_citations/1` (written only where `--out` points); reader list JSON in
tests/governance/r8/.
**Testing**: CTest `governance.r8_spec_history_{citation,squash,shallow,missing}` (cmake -P drivers) and
`governance.r8_spec_readers` plus `governance.r8_spec_readers_selftest` (repo_check).
**Target Platform**: Windows x64 primary; Linux and macOS through the same portable code.
**Project Type**: tooling (CLI subcommands).
**Performance Goals**: map of the live repository bounded by one `git rev-list`/`ls-tree` per feature folder; no
timing measurements in this feature.
**Constraints**: read-only for the repository (no ref, index or work tree writes); `-c protocol.allow=never` on every
Git call; ordinary ledger commands untouched (FR-006); no ledger schema change; shared file S2 (tools/ledger) after
MG-1001.
**Scale/Scope**: 1095 ledger features, about 700 spec folders.

## Constitution Check

- Principle I (platforms): portable C++20, no platform branch; Windows output unchanged for existing commands. PASS.
- Qt-free core: tooling only, mg_core untouched. PASS.
- Tooling in C++/CMake, no new Python. PASS.
- Offline default: no network; protocols disabled on every Git call. PASS.
- Preserve records: no edits to gated specs/ or the ledger; citations live in a separate file. PASS.
- Test-first with planted negatives (FR-009). PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1003-mg-1003-reachable-spec-history-read-api/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/ledger/spec_history.h, spec_history.cpp   # citation map, read, verify, audit (library API)
tools/ledger/CMakeLists.txt                       # adds spec_history.cpp
tools/ledger/main.cpp                             # `spec-history` subcommand dispatch
tools/repo_check/checks/spec_readers.cpp          # census check with --self-test
tests/governance/r8/spec_readers.json             # declared readers, complete: false
tests/ledger_cpp/spec_history/common.cmake        # disposable repo + ledger helpers
tests/ledger_cpp/spec_history/{citation,squash,shallow,missing}.cmake
tests/ledger_cpp/CMakeLists.txt                   # registers the four drivers
tests/repo_check/batches/r8-g1.cmake              # registers spec-readers and its self-test
```

**Structure Decision**: library code in mg_ledger_lib so MG-1086 and later F02 features reuse it; the census lives in
mg_repo_check with the other governance checks.

## Complexity Tracking

None.
