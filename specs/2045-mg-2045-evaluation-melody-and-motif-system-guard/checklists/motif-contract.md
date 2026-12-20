# Shared Motif Output Requirements Checklist (MG-2045)

**Purpose**: Unit tests for the requirements of the shared-motif list and its MCP and CLI output
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is "shared" defined with all three conditions (offsets, durations, intervals) and the two-part minimum? [Completeness, Spec §FR-001]
- [x] CHK002 Are all fields of an entry and of a part place named with units? [Completeness, Spec §FR-002, Data Model]
- [x] CHK003 Is the metric-reader search result recorded with the ids searched and the versioning consequence? [Completeness, Spec §FR-005]
- [x] CHK004 Is the CLI behaviour with `--track` defined? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is the truncation flag named identically wherever it appears (MCP, CLI, contract)? [Clarity, Spec §FR-004, Contract]
- [x] CHK006 Is the entry order defined unambiguously, including ties? [Clarity, Spec §Edge Cases, Data Model]

## Requirement Consistency

- [x] CHK007 Do spec, data model and contract agree on the bound (64) and the order? [Consistency]
- [x] CHK008 Is it stated that existing `score.motifs` and CLI output fields keep their content? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 Are the two planted pairs (rhythm-only, +5 transposed) and the planted skipped-step failure measurable? [Measurability, Spec §US1]

## Edge Cases and Non-Functional

- [x] CHK010 Are drums, repeats inside one part, three-part sharing and overlapping windows covered? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Are read-only, deterministic and offline behaviour and the bounded output stated? [Non-Functional, Spec §FR-006]
- [x] CHK012 Is the tool catalogue pin change for the output schema acknowledged as a dependency? [Dependency, Plan §Technical Context]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
