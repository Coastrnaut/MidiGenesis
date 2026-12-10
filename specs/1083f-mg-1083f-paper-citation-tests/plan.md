# Implementation Plan: Family D slice f: paper citation tests and helpers disposed

**Branch**: `round8/mg-1083efh-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

All three slice-f files have retained-Python subjects: test_citations.py imports scripts/experiments/citations.py
in-process (exception citations; lead rule T4 names citations.py's test), residual_family_holm_once.py counts stats.holm
calls inside the pre-MG-964 evidence copy oracle_evidence.py (an in-process observation), and tmpclean.py is a helper of
20 Python importers. The slice writes the per-assertion disposition (evidence/disposition.md), records the outcome in the
MG-1083f slice row, and adds no code; a site with a non-retained subject would get a native port, and none is expected.

## Technical Context

**Language/Version**: none new (records in Markdown and TSV)
**Primary Dependencies**: the census (tests/governance/r8/python_census.tsv) for subject classes
**Storage**: committed files only
**Testing**: governance.r8_python_census and its self-test; the four governance.r6_citations_* tests and
governance.r6_family_holm_once stay unchanged and must still pass
**Target Platform**: Windows x64 of record
**Project Type**: governance record
**Performance Goals**: n/a
**Constraints**: no registration, deviation, frozen, gated-spec or pinned-paper change; citations.py untouched
**Scale/Scope**: 2 test files (sites recounted in the record), 1 helper with 20 importers

## Constitution Check

- I Native toolchains: no Python added; nothing moved to Python (PASS).
- V Test-first, evidence: the record names file and line per site (PASS).
- VI Honest quality: the record says "0 converted" rather than implying progress (PASS).
- Scope constraint (citations exception, rule T4): honoured (PASS).

## Project Structure

```text
specs/1083f-mg-1083f-paper-citation-tests/
├── plan.md, research.md, data-model.md, quickstart.md
├── evidence/disposition.md
└── tasks.md
tests/governance/r8/family_d_slices.tsv   # MG-1083f row: assertions column records the outcome
```

**Structure Decision**: evidence-only slice; no contracts (no new interface).

## Complexity Tracking

None.
