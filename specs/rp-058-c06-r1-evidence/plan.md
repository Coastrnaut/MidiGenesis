# Implementation Plan: Evidence C06-R1 (RP-058)

**Branch**: `research/paper` (Spec Kit dir `rp-058-c06-r1-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-058-c06-r1-evidence/spec.md`

## Summary
Verify and merge the two scout candidates for C06-R1 (Saunders et al. 2022 as a link; Valmeekam et al. 2023 as
contrary), rewrite the reason's `argument_note` from counted and merged links only, and add a `no_direct_search`
trail because no link tests the mechanism on music. Research only; the umbrella pipeline of
`specs/rp-001-evidence-round2` is reused unchanged.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (`MidiGenesis-research/0.1` UA), arXiv
direct PDF (`https://arxiv.org/pdf/<id>`, >= 3 s spacing, 60 s on 429); `pdftotext` or equivalent for reading
**Storage**: `docs/lab/paper/evidence/literature/C06.json`, `lit/search-log-C06.jsonl`, `lit/screening-C06.csv`; PDFs in `docs/pdf/`
(gitignored)
**Testing**: JSON parses; contract checks in [contracts/merge-record.md](contracts/merge-record.md); quickstart
commands; `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is not required (no specs/MG/ledger files
of engineering touched) but may be run by the lead
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared
checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03); PDFs stay in the shared
gitignored `docs/pdf/` cache (Windows)
**Project Type**: research documentation feature
**Performance Goals**: n/a; at most 60 OpenAlex calls for the whole C06 package; on OpenAlex HTTP 429 no keyless or anonymous call is made: identity falls back to Crossref, DataCite, the arXiv
API or Europe PMC and the deviation is logged in `lit/search-log-C06.jsonl`
**Constraints**: open access only; quotes < 15 words; no git writes; no `.specify/feature.json`; writes only in the
three C06 lit files and this directory; Phase B only after the lead's "proceed"
**Scale/Scope**: 1 reason, 2 candidates, >= 6 no-direct queries

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries allowed by the worker brief; no personal data |
| V Evidence-backed delivery | PASS (adapted): each merged item verified (identity, sha256, locator); drops logged |
| VI Honest claims | PASS: directness by the umbrella definition; scout labels preserved, not inflated; contrary evidence merged |
| VII License/provenance | PASS: PDFs stay outside git with sha256; quotes < 15 words |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-058-c06-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C06.json              reason C06-R1: links, contrary, argument_note, no_direct_search
docs/lab/paper/evidence/literature/search-log-C06.jsonl  appended queries
docs/lab/paper/evidence/literature/screening-C06.csv     appended decisions
docs/pdf/                                cached PDFs (gitignored, read-only check unless re-fetch needed)
```
**Structure Decision**: edit only the C06-R1 object inside `C06.json`; other reasons are edited by RP-059..RP-061 in
the same session, serially, so there is a single writer.

## Complexity Tracking
None.
