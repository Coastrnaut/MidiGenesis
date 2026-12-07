# Implementation Plan: Evidence C13-R4 (uncertainty and missingness change interpretation)

**Branch**: none (research ledger task RP-089; Spec Kit dir `rp-089-c13-r4-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-089-c13-r4-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the 3 C13-R4 scout entries (Urbano, Schedl and Serra 2013; Yin et al. 2023; Madaan et al. 2024) and merge each
verified work into `links`; run one bounded search (at least 6 queries over OpenAlex and Crossref) for music-domain
evidence on missing or undefined metric values, merging a hit only after full verification or recording a one-line
`missingness_gap`; update the argument note to concede the sign-stability result and the missingness domain gap.
No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) one-liners for hashing and keyed JSON edits; Markdown/JSON/CSV
**Primary Dependencies**: OpenAlex (bearer key from file, never printed; `select=`, `per-page<=10`), Crossref (plain
User-Agent), cached PDFs in `docs/pdf/` (gitignored); arXiv PDF fetch only for a new OA hit (>= 3 s apart, 60 s on 429)
**Storage**: `docs/lab/paper/evidence/literature/C13.json` (reason C13-R4 only), `lit/search-log-C13.jsonl`, `lit/screening-C13.csv`
**Testing**: quickstart checks and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes; lead commits)
**Project Type**: research documentation (evidence feature)
**Performance Goals**: ~6 verification calls plus 6-10 search queries (within the 60-search worker limit)
**Constraints**: open access only; quotes < 15 words; no provider spend; writes only in the 3 lit files, `docs/pdf/`
and this directory; wait for "proceed"
**Scale/Scope**: 1 reason, 3 scout entries, 1 bounded search, 1 argument note

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: scholarly registries only; key as bearer header; no personal data in queries |
| Evidence-backed delivery | PASS: identity, cached hash and locator read before merge; search logged |
| Honest claims | PASS: missingness gap conceded if unfilled; rating-vs-metric uncertainty distinguished |
| License / provenance | PASS: PDFs in gitignored `docs/pdf/` with sha256 and source URL; short quotes only |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-089-c13-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C13.json              reason C13-R4 only (links, missingness_gap, argument_note)
docs/lab/paper/evidence/literature/search-log-C13.jsonl  verification and missingness queries, tagged RP-089
docs/lab/paper/evidence/literature/screening-C13.csv     one row per candidate decision
docs/pdf/                                new OA PDF only if the missingness search finds one
```
**Structure Decision**: keyed edits to reason C13-R4 only; reload `lit/C13.json` before each write.

## Complexity Tracking
None.
