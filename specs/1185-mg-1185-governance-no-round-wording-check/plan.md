# Implementation Plan: governance.no_round_wording check

**Branch**: `round8/specs` (spec folder `specs/1185-mg-1185-governance-no-round-wording-check`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1185-mg-1185-governance-no-round-wording-check/spec.md`

## Summary

Add `mg_repo_check round-wording --check` on top of MG-1184's matcher and allow-list reader (same source file, same
shared files in `docs/lab/history-words/`). It compares each area's live line and path counts with the committed
ratchet `docs/lab/history-words/engineering-ratchet.tsv`, fails above, hints below, refuses a ratchet value raised
against a base revision, and `--lower-ratchet` rewrites the file only downwards. Two build-independent CTest entries:
`governance.no_round_wording` (real tree) and `governance.no_round_wording_planted` (planted fixtures).

## Technical Context

**Language/Version**: C++20 in `mg_repo_check` (standard library only)

**Primary Dependencies**: MG-1184 (matcher, allow-list union, `mg_ledger registration-paths`); git (`ls-files`, `show REV:path`, `diff --name-only`)

**Storage**: `docs/lab/history-words/engineering-ratchet.tsv` (engineering-owned; research edits only its docs/lab row)

**Testing**: the two CTest entries above, labelled governance, in the Release suite, gate and three CIs

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: repository check

**Performance Goals**: same bound as MG-1184 (under 30 s full tree)

**Constraints**: read-only except `--lower-ratchet`; no regex or wildcard in rules files; holdout never read; one allow-list (no second list)

**Scale/Scope**: one mode of an existing subcommand, one ratchet file, one planted fixture set, two CTest entries

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 only |
| II Deterministic | PASS | sorted output, counts from the tracked list |
| V Test-first evidence | PASS | planted pass/fail fixtures (FR-008) before the real-tree entry |
| VI Honest claims | PASS | ratchet values are measured, never hand-raised |
| VII Provenance | PASS | allow-list reasons required; registration paths untouched |

## Project Structure

```text
specs/1185-mg-1185-governance-no-round-wording-check/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/no-round-wording-check.md
└── tasks.md

tools/repo_check/checks/round_wording.cpp          # --check, --lower-ratchet (MG-1184 file)
docs/lab/history-words/engineering-ratchet.tsv     # ratchet rows
tests/governance/r8/round_wording_check/           # planted fixtures (own allow-list, ratchet, tree)
tests/governance/r8/round_wording.cmake            # two CTest entries added beside MG-1184's
```

**Structure Decision**: extend MG-1184's subcommand rather than a new one, so both use one matcher and one allow-list.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/no-round-wording-check.md](contracts/no-round-wording-check.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
