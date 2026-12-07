# Implementation Plan: Evidence round 2 (RP-WP1)

**Branch**: `research/paper` (Spec Kit dir `rp-001-evidence-round2`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-001-evidence-round2/spec.md`

## Summary
Raise each of the 80 reasons (ledger RP-038..RP-117) to 3 independently verified full-text links with a direct link
where one exists, add an `argument_note` per reason, and regenerate the master paper artifacts. Workers search and
read; independent reviewers re-review; the integration lead merges with the existing paper toolchain. No product code.

## Technical Context
**Language/Version**: Python 3 (stdlib) for the paper toolchain; Markdown/JSON/CSV artifacts
**Primary Dependencies**: `docs/lab/paper/tools/integrate.py`; registries Crossref, DataCite, arXiv; OpenAlex (bearer key file)
**Storage**: per-claim files `docs/lab/paper/evidence/literature/C##.json`, `search-log-C##.jsonl`, `screening-C##.csv`, `review-*.json`; PDF cache `out/paper-cache/` (gitignored)
**Testing**: integration rerun + validation-report counts; ledger acceptance per RP task; `ctest -R "^(governance|docs)\."` not affected (no specs/MG files)
**Target Platform**: Windows research worktree `.claude/worktrees/research-paper`
**Project Type**: research documentation package
**Performance Goals**: P1 reasons first; arXiv >= 3 s between calls; <= 60 OpenAlex searches per worker
**Constraints**: lawful open access only, no personal data, no provider spend, quotes < 15 words, no padding
**Scale/Scope**: 80 reasons, ~40-80 new links, 20 claim files

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries the worker brief allows; no personal data |
| V Evidence-backed delivery | PASS (adapted): every counted link has review, locator, cache hash; no fabricated findings |
| VI Honest claims | PASS: abstract-only never counts; shortfalls reported; repository experiments not literature |
| VII License/provenance | PASS: PDFs cached outside git with sha256 and source URL; no copied text beyond short quotes |
| Native build gates | N/A: no C++/CMake change (doc/research-only rule: no native build) |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-001-evidence-round2/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/      C##.json, search-log-C##.jsonl, screening-C##.csv (workers); review-*.json (reviewers)
docs/lab/paper/tools/integrate.py   renders argument_note (lead)
docs/lab/paper/          assertionoutline.md, claim-evidence-matrix.csv, evidence-register.json,
                         bibliography.bib, counterarguments.md, validation-report.md (regenerated), ledger.json
out/paper-cache/         cached PDFs (gitignored)
```
**Structure Decision**: reuse the round-1 paper pipeline unchanged except one renderer addition for `argument_note`.

## Complexity Tracking
None.
