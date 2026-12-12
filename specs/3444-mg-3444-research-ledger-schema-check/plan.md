# Implementation Plan: Research ledger schema check

**Branch**: `specs/checkers-3444-2769` (ledger MG-3444) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3444-mg-3444-research-ledger-schema-check/spec.md`

## Summary

A new `mg_repo_check research-records` subcommand with the part `ledger`. MG-3445, MG-3446 and MG-3447 add the parts
`rules`, `registers` and `proposals` to the same subcommand, so the four features add one command, one batch file and
one self-test.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `tools/repo_check/repo_check.h` (readJson, TempTree, Cases, Reporter)
**Storage**: none (read-only)
**Testing**: CTest `governance.research_ledger_schema`, `governance.research_records_selftest`
**Target Platform**: Windows x64; Linux and macOS CI | **Project Type**: repository tool
**Performance Goals**: under 10 s on the current file (about 771 items)
**Constraints**: read-only, no process, no network; the ledger path is written once
**Scale/Scope**: about 150 lines plus the self-test

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ in an existing tool, no new Python |
| II Local-first, offline, deterministic | Pass |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: planted copies first |
| VI Honest quality claims | Pass: says what it does not check |
| VII Provenance, privacy, licence | Pass: reads two committed JSON files only |

Post-design re-check: unchanged (pass).

## Design

1. `research_records.h` holds the shared pieces: the default ledger path (one constant), the list of research ids read
   from the ledger, the id form (`RP-` and at least three digits), and a table of parts (name, run function, self-test
   function).
2. `research_records.cpp` reads `--part` and the shared options and calls the part. `--self-test` runs the planted
   cases of every part.
3. `research_ledger.cpp` is the part `ledger`. Order: top-level fields, then per item fields, id, status,
   superseded_by; then parents, once all ids are known. It collects all failures before it returns.
4. The planted copies are small ledgers built in the self-test, not copies of the real file.

## Project Structure

```text
tools/repo_check/checks/research_records.h            # new, shared by the four features
tools/repo_check/checks/research_records.cpp          # new, subcommand
tools/repo_check/checks/research_ledger.cpp           # new, part ledger
tests/repo_check/batches/research-records.cmake       # new, two registrations
tests/repo_check/parity/research-records.json         # new, required by batch-parity
tests/governance/repo_structure/repo_check_subcommands.txt   # + research-records
tests/governance/dispositions.json, tests/test-audit.tsv     # + two tests
```

**Structure Decision**: contract in [contracts/research-records.md](contracts/research-records.md). No data-model.md:
the fields are listed in spec FR-003 to FR-008.

## Complexity Tracking

None.
