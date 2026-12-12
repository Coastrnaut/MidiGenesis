# Implementation Plan: Check of research wording proposals

**Branch**: `specs/checkers-3444-2769` (ledger MG-3447) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3447-mg-3447-wording-proposal-check/spec.md`

## Summary

The part `proposals` of `mg_repo_check research-records` (MG-3444). Without a file name it checks the form of all
proposals in the committed review files; with `--proposal <file>` it also looks up each old text in its target file.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `repo_check.h`, `research_records.h` (MG-3444)
**Storage**: none (read-only)
**Testing**: CTest `governance.research_proposals`; planted cases in `governance.research_records_selftest`
**Target Platform**: Windows x64; Linux and macOS CI | **Project Type**: repository tool
**Constraints**: read-only, starts no program, plain text comparison
**Scale/Scope**: about 130 lines plus planted cases; 94 proposals and 4 additions today

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ in an existing tool |
| II Local-first, offline, deterministic | Pass: files in name order |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: planted files first |
| VI Honest quality claims | Pass: recounting numbers is named as a human step |
| VII Provenance, privacy, licence | Pass |

Post-design re-check: unchanged (pass).

## Design

1. Walk each review file's JSON tree; collect entries by FR-001 with their place.
2. The target: look in the place for `argument-nodes/C` and two digits, else for the first `C` and two digits, else in
   the review file's name. Claim records lie beside the review files, argument nodes in
   `docs/lab/paper/argument-nodes`.
3. Text lookup: for a claim record compare against every text value after JSON decoding, so that escaped characters do
   not matter; for an argument node against the file text with line ends made equal. Count all occurrences.

## Project Structure

```text
tools/repo_check/checks/research_proposals.cpp    # new, part proposals
tools/repo_check/checks/research_records.cpp      # + the part and --proposal (--literature-dir from MG-3446, else added here)
tests/repo_check/batches/research-records.cmake   # + governance.research_proposals
tests/repo_check/parity/research-records.json, tests/governance/dispositions.json, tests/test-audit.tsv   # + the test
```

**Structure Decision**: no new subcommand; no data-model.md, the one entry type is in spec FR-001 and FR-002.

## Complexity Tracking

None.
