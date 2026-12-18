# Implementation Plan: Gate manifest binds compiler version and binary hashes

**Branch**: `feat/mg-3693-gate-manifest` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The gate runner's manifest writer gains a trailing `build` block. It holds the compiler banner, the Qt version, the
preset family, the commit, the clean-tree flag and the sha256 of every `.exe` and `.dll` in `build/<family>/Release`,
recomputed at each write. A standalone CMake script, `cmake/drop_match.cmake`, matches a drop's `SHA256SUMS` against the
passed gate manifests of the same commit and reports `match`, `differs` or `no gate` (exit 0, 1, 2; refusals exit 3).
The tests use planted repositories only.

## Technical Context

**Language/Version**: CMake script mode (3.25+, the gate's minimum)
**Primary Dependencies**: none new (`file(SHA256)`, `string(JSON)`, `execute_process`)
**Storage**: the gate's evidence folder (read and written as today); drop folders (read only)
**Testing**: a new CTest script test `governance.gate_build_manifest` (planted repositories, evidence and drops) plus the
updated `governance.gate_preset_family_manifest` key lists
**Target Platform**: Windows x64 of record; the script code is platform-neutral (Linux and macOS gate runs get `--version`)
**Project Type**: build tooling
**Performance Goals**: the block adds a few seconds per manifest write (61 binaries, 332 MB: about 3 s of hashing)
**Constraints**: no real gate run in tests; nothing pushed before 09:30 EST on 2026-12-18; no Python; offline
**Scale/Scope**: one function in gate.cmake, one new script, one new test, two key-list updates, docs

## Constitution Check

- I Native toolchains: CMake only; Windows outputs unchanged (the manifest only gains a key). PASS
- II Offline and deterministic core: no network; mg_core untouched. PASS
- V Proportionate verification: planted tests for each acceptance item, and targeted tests only. PASS
- VI Honest records: an unreadable version is `unknown`, never blank or guessed. PASS
- VII Provenance: the binary hashes make the provenance of a drop checkable. PASS
- Workflow: no gate.cmake push before the 09:00 gate is over; history and evidence files are never rewritten. PASS

Re-check after design: no change. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3693-mg-3693-gate-binary-manifest/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/build-block.md
├── contracts/drop-match.md
└── checklists/
```

### Source Code (repository root)

```text
cmake/gate.cmake                                   # _gate_build_block(): the block; _gate_write_manifest appends it
cmake/drop_match.cmake                             # new: cmake -DDROP=<dir> [-DCOMMIT=] [-DEVIDENCE=] -P cmake/drop_match.cmake
tests/governance/gate_build_manifest_test.cmake    # new planted test
tests/governance/gate_preset_family_manifest_test.cmake  # expected key lists gain "build"
tests/governance/CMakeLists.txt                    # registers governance.gate_build_manifest
docs/cli/README.md                                 # the block and the command
```

**Structure Decision**: The block writer lives inside gate.cmake. The gate tests copy only gate.cmake and two helpers
into their planted repositories, so a new include would break them. The matcher is a separate script because it never
runs a gate.

## Complexity Tracking

None.
