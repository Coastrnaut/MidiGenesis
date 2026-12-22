# Implementation Plan: Archive-open report separates lost music from unavailable transcripts (MG-2535 part 1)

**Branch**: `feat/r7-g002-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2535-mg-2535-extends-mg-490-audit-persistence-privacy-provider-consent-or/spec.md`

## Summary

A new Qt-free read model, `buildArchiveOpenReport`, reads an opened song's MG-490 audit rows, its blobs and its MG-491
transcript metadata and returns three separate statements: lost music (linked result blob not stored), unavailable
transcripts (by one reason each) and exchanges with no candidate or approval. `midigenesis_ws restore` builds it after
the restore or archive import and prints the three lines after its existing output (and as three JSON fields). The
existing proofs for AC-3, AC-5 and AC-6 are named; AC-3 gets a new check against the accepted revision. No schema,
archive-format or golden change.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core workspace (store.h, provider_audit.h, transcripts.h, archive.h, backup.h)

**Storage**: existing workspace store; read only

**Testing**: Qt-free `mg_core_tests` program in tests/core_standalone (in-memory store from service.h), CTest
`backlog.r8_262.ac01` and `backlog.r8_262.ac03`, registered in tests/privacy_provider.cmake

**Target Platform**: Windows x64 of record; Linux and macOS dev

**Project Type**: library + CLI

**Performance Goals**: one pass over the audit rows; at most a few thousand rows per song

**Constraints**: mg_core never links Qt; no network; report holds counts, reasons and sequence numbers only

**Scale/Scope**: one header, one source file, a small CLI edit, one test program, two CTest entries

## Constitution Check

- I Native toolchains: plain C++/CMake. Pass.
- II Local-first, deterministic core: the report is a pure read of the store; no network. Pass.
- III Modular engines: new mg_core read model, the CLI only formats it. Pass.
- V Proportionate verification: targeted CTest checks with a planted fault (combined line). Pass.
- VI Honest claims: "none" is only printed when the counts are zero. Pass.
- VII Privacy: no text, key or path in the report; proved with planted values. Pass.

Post-design re-check: unchanged, Pass.

## Project Structure

### Documentation (this feature)

```text
specs/2535-mg-2535-extends-mg-490-audit-persistence-privacy-provider-consent-or/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/archive-open-report.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/archive_open_report.h   # new: report types, builder, text lines, JSON
src/workspace/archive_open_report.cpp                 # new
src/CMakeLists.txt (or the workspace source list)     # add the source to mg_core
src/cli_ws/ws_cli.cpp                                 # cmdRestore prints the report
tests/core_standalone/archive_open_report_check.cpp   # new: AC-1, AC-3, AC-4, planted values, planted fault
tests/privacy_provider.cmake                          # register backlog.r8_262.ac01, backlog.r8_262.ac03
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows if the core filter drops the new tests
```

**Structure Decision**: the report lives next to the other workspace read models in mg_core so the studio can reuse it;
the CLI is the only caller in part 1.

## Proof table (AC-5, AC-6: existing tests)

| AC | Test | What it proves |
|----|------|----------------|
| AC-1 | backlog.r8_262.ac01 (new) | lost music and unavailable transcripts are separate, both always stated |
| AC-3 | backlog.r8_262.ac03 (new) | row's result hash, attempt and revision agree with the accepted revision; no planted text |
| AC-4 | backlog.r8_262.ac01 (new) | the no-candidate-or-approval statement lists unlinked exchanges |
| AC-5 | docs.audit_fields, docs.audit_fields_selftest | the privacy guide's recorded-field list equals the code's |
| AC-6 | core.transcript_vault_standalone, test_transcript_dpapi (MG-491); test_transcript_controls (MG-492) | encrypted transcripts and Tools > Transcripts controls |

Results 2026-12-21 (slot 2, Release Ninja): backlog.r8_262.ac01, backlog.r8_262.ac03, docs.audit_fields,
docs.audit_fields_selftest, core.transcript_vault_standalone, test_transcript_dpapi, test_transcript_controls,
test_ws_cli_backup (restore lines), test_ws_cli, test_provider_audit_sqlite and the archive/restore suites pass. Planted
fault (music-lost line dropped) fails backlog.r8_262.ac01 at the empty-song check. Goldens: none changed; the generated
interface index row of `midigenesis_ws restore` now names MG-2535.

## Split (reported to the lead)

AC-2: a separate generation reasoning token count in the usage record needs store migration 0012 and a new field through
the audit, budget and export paths; proposed as its own id.

## Complexity Tracking

No violations.
