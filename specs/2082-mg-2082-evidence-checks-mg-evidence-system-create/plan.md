# Implementation Plan: tamper-evident revision history check and PROV export (MG-2082)

**Branch**: `feat/g-evidence-checks` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2082-mg-2082-evidence-checks-mg-evidence-system-create/spec.md`

## Summary

Two read-only mg_evidence commands over the MG-3632 revision store: `history verify` checks every record's own digest
(the identity rule of the store: id = SHA-256 of the record without id, the record including the parent id) and walks
each revision's ancestry, so an edited ancestor breaks every descendant; `history prov` exports a verified title as
PROV-JSON. No stored format changes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (`mg::exper::digestOf`, `without`, `readJson`, `fileDigest` of experiment_io.h; the
store layout of revision_store.h); no Qt
**Storage**: reads `<store>/revisions/*.json` and `<store>/artifacts/<sha256>`; writes only `--out`
**Testing**: one driver `mg_evidence_history_test` (links mg_evidence_lib, plants a store with `mg::rev::RevisionStore`,
tampers it, calls the command line in process); exit code is the verdict
**Target Platform**: Windows x64 (of record), Linux, macOS
**Project Type**: CLI tool (tools/evidence)
**Performance Goals**: linear in revisions times chain depth; planted stores are tiny
**Constraints**: offline; no process starts; deterministic output
**Scale/Scope**: about 250 lines plus a test driver

## Constitution Check

- I Native toolchains: portable C++. PASS
- II Offline deterministic core: mg_core untouched (only used). PASS
- V Proportionate verification: planted in-place edit, renamed edit, artifact edit, title filter, PROV shape. PASS
- VI Honest claims: "PROV-JSON member names checked", not "schema-validated" (spec Clarifications). PASS
- VII Provenance and privacy: the store holds digests only; no holdout or run folder read. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2082-mg-2082-evidence-checks-mg-evidence-system-create/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/history.h, tools/evidence/history.cpp   # verify + prov, command table
tools/evidence/commands.cpp                             # register historyCommands()
tools/evidence/CMakeLists.txt                           # add history.cpp
tests/evidence/history/test_history.cpp                 # planted store driver
tests/evidence/CMakeLists.txt                           # backlog.cap_0484a.ac01_revision_history_tamper_evident, evidence.history_prov
```

**Structure Decision**: one source pair beside the other mg_evidence commands.

## Complexity Tracking

None.
