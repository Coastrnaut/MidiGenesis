# Implementation Plan: Evidence C06-R3 (RP-060)

**Branch**: `research/paper` (Spec Kit dir `rp-060-c06-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-060-c06-r3-evidence/spec.md`

## Summary
Verify the five scout-llm candidates for C06-R3; merge Another Turn, the multi-turn code-generation study and ProCo
into `links` when verified (each a different method), and Snell et al. and MINT into `contrary`; rewrite the
`argument_note` to state early saturation and concede task dependence; add a `no_direct_search` trail (no music study
of revision rounds). Same pipeline and constraints as RP-058.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer header), Crossref, ACL Anthology (2026 EMNLP record), arXiv direct PDF
(>= 3 s spacing; 60 s on 429); text extraction for locators
**Storage**: `docs/lab/paper/evidence/literature/C06.json`, `search-log-C06.jsonl`, `screening-C06.csv`; PDFs in `docs/pdf/`
**Testing**: contract [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared
checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03); PDFs stay in the shared
gitignored `docs/pdf/` cache
**Project Type**: research documentation feature
**Performance Goals**: n/a; shares the C06 budget of <= 60 OpenAlex calls; on OpenAlex HTTP 429 no keyless or anonymous call is made: identity falls back to Crossref, DataCite, the arXiv
API or Europe PMC and the deviation is logged in `lit/search-log-C06.jsonl`
**Constraints**: as RP-058
**Scale/Scope**: 1 reason, 5 candidates, >= 6 no-direct queries

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: scholarly registries only; no personal data |
| V Evidence-backed delivery | PASS (adapted): every merge verified; contrary placement by finding as read |
| VI Honest claims | PASS: continued-gain results recorded as contrary, not hidden; uninformative-feedback transfer limit stated |
| VII License/provenance | PASS |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-060-c06-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C06.json              reason C06-R3 only
docs/lab/paper/evidence/literature/search-log-C06.jsonl  appended
docs/lab/paper/evidence/literature/screening-C06.csv     appended
docs/pdf/                                cached PDFs (gitignored)
```
**Structure Decision**: single writer, serial after RP-058 and RP-059.

## Complexity Tracking
None.
