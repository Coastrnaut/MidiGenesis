# Implementation Plan: MG-3459 Fewer engineering pages

**Branch**: `feat/b1000-docs-a` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Three removals and one guard, each in its own commit:

1. **Results page.** `docs/lab/engineering/rounds/round3/performance/measured-results.md` takes the eight measurement pages whole and the
   observed results of the notes that will go (FR-003, FR-004). It comes first, so that nothing is missing in between.
2. **Retire 239 notes**, change the links of the pages that stay, and add the retired list
   `specs/1113-mg-1113-reader-migration-resource-moves/waves/W2.tsv` (FR-002, FR-008, FR-009).
3. **Guard**: `moved-paths-unread` learns the row kind `retired`, with planted cases (FR-008). Its commit comes before the retired list.
4. **Schemas**: 31 files become `tools/evidence/record-schemas.json`, one schema per line; the text-boundary test reads it (FR-005..007).

`pages.tsv` in this folder is the page table (FR-001).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: the repository check tool, the core JSON reader | **Storage**: tracked files |
**Testing**: `governance.r8_moved_paths_unread`, its self-test, `ai.untrusted_text_boundary` (written and compiled, run at the one
full test run) | **Target Platform**: Windows x64; the changed code has no platform part | **Constraints**: no product output
changes; no ledger, hold-list, registration or pinned file changes; nothing under the sealed folders is opened |
**Scale/Scope**: 306 files considered, 277 fewer at the end

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | PASS: C++ and CMake only; the comparison scripts are one-off and not committed |
| II Deterministic core | PASS: no change under the core folders |
| V Test-first evidence | PASS: the planted cases are written with the new rule |
| VI Honest counting | PASS: kept pages are listed with their reason; nothing is called passed |
| VII Provenance | PASS: table rows name the content hash and the last commit that holds the file |

After the design: PASS.

## Project Structure

```text
docs/lab/engineering/rounds/round3/performance/measured-results.md   new
docs/lab/engineering/rounds/round3/{ux,adr,evaluation}/*, round4/ux/* links of eight pages
tools/repo_check/checks/moved_paths_unread.cpp                       row kind `retired` and planted cases
tools/evidence/record-schemas.json                                   new, 31 schemas
tests/ai/boundary/{untrusted_text_boundary_check.cpp,boundary.cmake} reads the one file
tools/evidence/reproduce_label.h                                     comment
specs/1113-.../waves/W2.tsv, specs/3459-.../pages.tsv                tables
```

## Complexity Tracking

No deviation from the constitution.
