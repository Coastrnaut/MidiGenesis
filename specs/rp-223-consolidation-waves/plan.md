# Implementation Plan: Consolidation waves, merge with no deletion (RP-223)

**Feature Directory**: `specs/rp-223-consolidation-waves` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-223-consolidation-waves/spec.md`

## Summary

Carry out the RP-189 "merge" actions in small waves. This run does wave 1: 6 living research sources into 3 targets
(T11 `docs/lab/songwriter-guide.md`, T9 `docs/lab/paper/candidate-studies.md`, T5 `docs/lab/paper/experiments.md`),
listed in `docs/lab/research-review-audit/rp-223/wave-1.txt`. Each source is appended to its target under a "Merged
from" section, the source body becomes one pointer line, markdown readers in research-owned documents are re-pointed,
and a wave record is written. Documentation only: no code, build, test run, binary, token or provider call.

## Technical Context

**Language/Version**: Markdown documents only (no code)
**Primary Dependencies**: RP-189 inventory.tsv and merge-map.md; rp-189/registration-paths.txt; rp-233/allow-list.tsv
**Storage**: files in the research/paper worktree; the research lead commits
**Testing**: fixed-string searches (git grep with the fixed-string option) for readers and code readers; an offline
relative-link existence check over changed files; line counts; the governance/docs ctest run is the research lead's,
through the build token (FR-011)
**Target Platform**: repository documents
**Project Type**: research documentation (doc-only)
**Performance Goals**: not applicable
**Constraints**: never open, list or search any path containing "holdout"; no deletion; no edits to protected,
registered, frozen, parked, engineering-owned, owner, code or other specs paths; plain English, no regex in text
**Scale/Scope**: wave 1 = 6 sources (462 lines in total) into 3 targets

## Constitution Check

- I. Native toolchains: no change (no build). PASS.
- II. Core offline and deterministic: no code touched. PASS.
- V. Evidence-backed delivery: wave record gives before/after counts and reader lists; the governance/docs ctest stays
  with the research lead before recording. PASS.
- VI. No unsupported claims: content is moved verbatim in meaning; numbers, dates and hashes copied exactly. PASS.
- VII. Provenance and licence: each merged section names its source path and date; git keeps history; no file deleted.
  PASS.
- Workflow: all eight Spec Kit skills, checklists 100% before implement. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-223-consolidation-waves/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/wave-files.md
├── checklists/requirements.md
├── checklists/review.md
└── tasks.md
```

### Files changed by wave 1

```text
docs/lab/research-review-audit/rp-223/wave-1.txt        (new; the wave list)
docs/lab/research-review-audit/rp-223/wave-1-record.md  (new; the wave record)
docs/lab/songwriter-guide.md, docs/lab/paper/candidate-studies.md, docs/lab/paper/experiments.md   (appended)
the 6 sources in wave-1.txt                              (body replaced by one pointer line)
research-owned documents that link to a source           (links re-pointed)
```

**Structure Decision**: one wave list and one wave record per wave in `docs/lab/research-review-audit/rp-223/`.

## Complexity Tracking

None.
