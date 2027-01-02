# Implementation Plan: A lineage record holds the hash of the file it names

**Branch**: `feat/mg-4089-5003-5004-evidence-lists` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/5004-mg-5004-lineage-hash-of-named-file/spec.md`

## Summary

`lineage write` hashes the named file as it is in the bundle and gives every file other than `result.json` an entry name of its own.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: `mg_evidence_lib`; no new library

**Storage**: `*.prov.json`; schema number unchanged

**Testing**: CTest, `evidence.listing_lineage`; the committed reference record (`tests/r6/paper/lineage/golden-lineage.json`) for the unchanged case

**Target Platform**: Windows x64; Linux and macOS through the same code

**Project Type**: command-line tool

**Performance Goals**: as before

**Constraints**: records of `result.json` files stay byte for byte

**Scale/Scope**: one function in lineage.cpp

## Constitution Check

| Principle | Result |
|---|---|
| Platform rules, no Qt in the core | Pass: tools/evidence only |
| Offline | Pass |
| Tools in C++ and CMake, no new Python | Pass |
| Evidence and records | Pass: no stored record is changed |
| Tests before acceptance | Pass |

No violation. Checked again after the design: the same.

## Design

1. `lineageRecord` gets the bundle's entries. The hash is that of `content/<path>`, the same text that `lineage check` hashes.
2. Entry name: `r6:result/<folder>` for `<folder>/result.json`, else `r6:result/<path>`.
3. The run's own relations (manifest, inputs, programs) are written with its first named file only. Each further file of the run gets its three relations: used by the table, made by the run, derived from the entry.
4. `lineage check` needs no change: it already compares each file entry's path and hash. It finds old records with a wrong hash and says so.

No new text for the owner.

## Project Structure

### Documentation (this feature)

```text
specs/5004-mg-5004-lineage-hash-of-named-file/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/lineage-record.md
└── checklists/
```

### Source Code (repository root)

```text
tools/evidence/lineage.cpp
tests/evidence/listing/test_listing.cpp
```

**Structure Decision**: a change in place.

## Complexity Tracking

No violation to justify.
