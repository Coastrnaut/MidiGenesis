# Implementation Plan: Two proposed limits (P3 and P7) are adopted or closed

**Branch**: `feat/mg-3532-3535` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Record a disposition for P3, P7 and the eleven RP-773 process asks and records in one new section of
docs/lab/engineering/backlog.md, and add one "Unallocated and held items" row for the ask that stays open (fuzz
recheck). Every fact is checked against the tree first (research.md). Nothing in the gate, CI or tests changes.

## Technical Context

**Language/Version**: Markdown (documentation only)
**Primary Dependencies**: none
**Storage**: docs/lab/engineering/backlog.md
**Testing**: docs.jargon_check (plus negative and selftest), `git diff --stat` for no new tracked docs file, and a scratch check that every
test name in the new section is in `ctest -N` of the Release tree
**Target Platform**: repository documentation
**Project Type**: documentation record
**Performance Goals**: n/a
**Constraints**: no new tracked docs file (40-file cap); plain English; no gate, CI or test change
**Scale/Scope**: 13 rows plus 1 held-items row

## Constitution Check

- No product, build or test change; Qt-free core untouched. Pass.
- Owner-decision boundary: "not adopted" keeps the gate unchanged (the conservative option) and is recorded as a
  reversible lead decision; research's owner packet card 29 needs no owner words. Pass.
- Docs cap: section in an existing file. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/3534-mg-3534-ratchets-adopt-or-close/  spec, plan, research, data-model, quickstart, tasks, checklists/
docs/lab/engineering/backlog.md               new section after "Unallocated and held items"; one new table row there
```

**Structure Decision**: one section, one table; no contracts (no interface).
