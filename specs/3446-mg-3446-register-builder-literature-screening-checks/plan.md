# Implementation Plan: Checks for the literature and screening registers

**Branch**: `specs/checkers-3444-2769` (ledger MG-3446) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3446-mg-3446-register-builder-literature-screening-checks/spec.md`

## Summary

The part `registers` of `mg_repo_check research-records` (MG-3444). It reads the 20 claim records, their screening files
and the matrix, collects breaks per rule and claim, and compares the broken rows with a tracked table.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `repo_check.h`, `research_records.h` (MG-3444)
**Storage**: read-only, except that a person edits the table of known breaks by hand
**Testing**: CTest `governance.research_registers`; planted cases in `governance.research_records_selftest`
**Target Platform**: Windows x64; Linux and macOS CI | **Project Type**: repository tool
**Constraints**: no change to research files or to the research script; no new Python; no regular expressions
**Scale/Scope**: about 300 lines plus planted cases; 501 links, 554 contrary entries, 1,208 screening rows

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ in an existing tool |
| II Local-first, offline, deterministic | Pass: sorted by rule, claim, row |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: one planted break per rule first |
| VI Honest quality claims | Pass: known old breaks are printed with every pass |
| VII Provenance, privacy, licence | Pass: protects the literature trail; own experiments stay out of it |

Post-design re-check: unchanged (pass).

## Design

1. Read all claim records into a flat list of entries: claim, scope (reason id, or the claim id for `claim_contrary`),
   kind (link or contrary), work key. Only `reasons[].links`, `reasons[].contrary` and `claim_contrary` are
   read; answers come from every list in the `redteam_response` of a reason or of the
   claim; plain texts in such a list are leads, not answers.
2. Each rule is one small function that adds breaks (rule, claim, row text) to one list.
3. Titles are compared with lower-case letters and digits only. Work keys are compared in lower case between record and
   matrix.
4. The screening files need a reader for quoted CSV fields (a comma, a quote or a line break inside quotes); none exists
   in the tool yet, so about 30 lines are added in the same file.
5. Last step: compare the names of the broken rows with the table in both directions, print failures and totals.
6. The header of a CSV file is checked once for the needed columns; a file without rows and a claim record without links
   stop the run.

## Project Structure

```text
tools/repo_check/checks/research_registers.cpp    # new, part registers
tools/repo_check/checks/research_records.cpp      # + the part, --literature-dir, --matrix, --known, --print-known
tests/repo_check/research_registers_known.tsv     # new, one line per known broken row
tests/repo_check/batches/research-records.cmake   # + governance.research_registers
tests/repo_check/parity/research-records.json, tests/governance/dispositions.json, tests/test-audit.tsv   # + the test
```

**Structure Decision**: formats in [contracts/registers-part.md](contracts/registers-part.md); no data-model.md.

## Complexity Tracking

None.
