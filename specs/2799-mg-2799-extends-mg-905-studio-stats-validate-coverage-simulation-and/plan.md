# Implementation Plan: stats-entry-parity (MG-2799)

**Branch**: `feat/g-tooling-checks` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One new self-registering mg_repo_check source, tools/repo_check/checks/stats_entry_parity.cpp, with planted self-test
cases; one committed record tests/governance/repo_structure/stats_entry_parity.tsv; two CTest registrations in
tests/repo_check/batches/mg-2799.cmake; the subcommand name added to tests/governance/repo_structure/repo_check_subcommands.txt.

## Technical Context

**Language**: C++20 (mg_repo_check, Qt-free tool) | **Dependencies**: none new | **Testing**: `backlog.r8_526.ac01`
(--self-test), `backlog.r8_526.ac02` (real tree), `governance.r8_repo_check_subcommands`
**Constraints**: read-only, offline, no process start | **Scale**: 62 entry files, 20 ids, about 300 lines

## Constitution Check

I native toolchains: pass (C++). II offline: pass. V proportionate: planted faults per defect kind. VI honest claims:
prints "every method covered: no" and the open ids, retires nothing. Re-check after design: unchanged.

## Design

1. Read validated_methods.json `methods` keys (regex over the `"methods"` object's member names: the object is flat,
   one `"<id>": {` per method), cases.json `"method": "<x>"` values, stats_oracle_coverage.tsv parity column, the list
   of tools/evidence/entries/e*.cpp (directory listing, sorted) and whether scripts/experiments/stats.py exists.
2. Per entry: ids named as `"<id>"` in the source; uncovered = ids without a case.
3. Record compare: row per entry with at least one id; `-` for an empty uncovered list; ids joined with `;`.
4. Retirement: stats.py absent and (any uncovered entry id, any id without a case, any oracle row `-`) -> `retired-early`.
5. Output: DEFECT lines; `UNCOVERED <id>: <entries or ->` lines; `stats entry parity: OK (<e> entries, <m> methods,
   <u> without a parity case, <o> oracle functions uncovered; every method covered: yes|no)` or `... FAIL (<d> defects)`.
   Exit 0, 1, 2 as the other checks.

Contract: [contracts/stats-entry-parity.md](contracts/stats-entry-parity.md).
