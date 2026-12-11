# Implementation Plan: Round wording inventory and allow-list

**Branch**: `round8/specs` (spec folder `specs/1184-mg-1184-round-wording-inventory-and-allow-list`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1184-mg-1184-round-wording-inventory-and-allow-list/spec.md`

## Summary

Add the read-only `mg_repo_check round-wording` subcommand (`--inventory`, `--summary`, `--write-baseline`). It lists
tracked text files from git, matches two plain word lists by string comparison (no regex), classes every match as
`kept`, `other-meaning` or `live`, and prints a tab-separated table and per-area counts. The word lists and allow-lists
live in the shared folder `docs/lab/history-words/` (research/paper d797758c1): research owns `research-terms.txt` and
`research-allow-list.tsv`; engineering adds `engineering-joined-terms.txt`, `engineering-other-meanings.txt` and
`engineering-allow-list.tsv` (same three-column format). The allow-list the command uses is the union of the two
allow-list files. The 23 registration paths come from a new read-only `mg_ledger registration-paths` command, never
from a copy.

## Technical Context

**Language/Version**: C++20 in `mg_repo_check` (standard library only); one read-only command added to `mg_ledger`

**Primary Dependencies**: `git ls-files -z` (tracked list) through the existing process helper; `tools/ledger/repath.h` `registrationPaths()` behind `mg_ledger registration-paths`

**Storage**: shared plain files under `docs/lab/history-words/` (engineering-* files written by this feature; research-* files read only)

**Testing**: CTest `governance.round_wording_inventory` (planted tree; registered in tests/governance/CMakeLists.txt) plus a real-tree run comparing counts with the plain recount

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: repository check tool

**Performance Goals**: full tree (about 25,000 tracked files) under 30 s

**Constraints**: read-only (FR-009), no regex (FR-002), never lists or opens a path containing the holdout folder name, binary files skipped, registration paths never edited (CLAUDE.md registration rule)

**Scale/Scope**: one subcommand, three engineering data files, one ledger read command, one test with a planted tree

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20, no platform code (git is already a tool dependency) |
| II Deterministic | PASS | sorted rows, byte-identical output on one checkout (FR-009) |
| III Safe integrations | N/A | |
| IV MIDI correctness | N/A | |
| V Test-first evidence | PASS | planted rows of each class must be reported exactly before the real tree is counted |
| VI Honest claims | PASS | counts recomputable by a plain `git grep` line (FR-010) |
| VII Provenance | PASS | every kept row has a reason; registration files untouched |

## Project Structure

### Documentation (this feature)

```text
specs/1184-mg-1184-round-wording-inventory-and-allow-list/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/round-wording-inventory.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/round_wording.cpp        # inventory, summary, baseline (shared reader used by MG-1185)
tools/ledger/main.cpp, tools/ledger/repath.*     # `mg_ledger registration-paths` (read-only print)
docs/lab/history-words/engineering-joined-terms.txt
docs/lab/history-words/engineering-other-meanings.txt
docs/lab/history-words/engineering-allow-list.tsv
tests/governance/r8/round_wording/ (planted tree), tests/governance/r8/round_wording.cmake
tests/governance/r8/repo_check_subcommands.txt   # round-wording added
```

**Structure Decision**: one subcommand file holding the matcher and the allow-list reader so MG-1185's check reuses
them; data in the shared folder so research and engineering read the same files.

## Phase 0 and Phase 1 outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/round-wording-inventory.md](contracts/round-wording-inventory.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
