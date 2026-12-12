# Implementation Plan: Lint for source notes in research rules files

**Branch**: `specs/checkers-3444-2769` (ledger MG-3445) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3445-mg-3445-research-rules-source-note-lint/spec.md`

## Summary

The part `rules` of `mg_repo_check research-records` (MG-3444). It reads the rules folder line by line and looks up the
research ids of source notes in the ledger's id list.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `research_records.h` (ledger path, id list, id form) from MG-3444
**Storage**: none (read-only)
**Testing**: CTest `governance.research_rules_sources`; planted cases in `governance.research_records_selftest`
**Target Platform**: Windows x64; Linux and macOS CI | **Project Type**: repository tool
**Constraints**: read-only; plain text comparison, no regular expressions
**Scale/Scope**: about 100 lines plus planted cases; 9 files today

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ in an existing tool |
| II Local-first, offline, deterministic | Pass: files in name order |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: planted files first |
| VI Honest quality claims | Pass: 0 files is said |
| VII Provenance, privacy, licence | Pass: strengthens the trail from rule to research item |

Post-design re-check: unchanged (pass).

## Design

1. List the `.md` files directly in the folder, sorted by name; check the file name.
2. For each line: skip code blocks (between lines that start with three backquotes) and remove text between single
   backquotes; drop leading spaces and one list mark (`-` or `*`).
3. A line starting with `From:`, or with `source` followed by an optional colon, spaces and `RP-`, is a source note.
   Other lines that start with the word "source" are prose.
4. For a `source` line compare the whole start with `source: RP-` and digits. For every `RP-` in a source note read the
   digits, judge the form and look the id up.

## Project Structure

```text
tools/repo_check/checks/research_rules.cpp        # new, part rules
tools/repo_check/checks/research_records.cpp      # + the part and --rules-dir
tests/repo_check/batches/research-records.cmake   # + governance.research_rules_sources
tests/repo_check/parity/research-records.json, tests/governance/dispositions.json, tests/test-audit.tsv   # + the test
```

**Structure Decision**: no new subcommand. No data-model.md: there is no data beyond the two note forms.

## Complexity Tracking

None.
