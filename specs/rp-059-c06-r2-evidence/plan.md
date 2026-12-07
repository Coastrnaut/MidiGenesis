# Implementation Plan: Evidence C06-R2 (RP-059)

**Branch**: `research/paper` (Spec Kit dir `rp-059-c06-r2-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-059-c06-r2-evidence/spec.md`

## Summary
Verify six candidate works for C06-R2 (MusiChat, Louie et al., minimal code edits, Precise Debugging Benchmark, RARR,
Snell et al.), merge those that pass and add a direct study or a new method, place Snell et al. once in `links` with
its selector caveat, rewrite the `argument_note`, and either record the first direct (music) link or a
`no_direct_search` trail. Same pipeline and constraints as RP-058.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref, ACL Anthology pages for the 2026 EMNLP
records, arXiv direct PDF (>= 3 s spacing; 60 s on 429); text extraction for locator reading
**Storage**: `docs/lab/paper/evidence/literature/C06.json`, `search-log-C06.jsonl`, `screening-C06.csv`; PDFs in `docs/pdf/`
**Testing**: contract [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared
checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03); PDFs stay in the shared
gitignored `docs/pdf/` cache
**Project Type**: research documentation feature
**Performance Goals**: n/a; shares the C06 budget of <= 60 OpenAlex calls; on OpenAlex HTTP 429 no keyless or anonymous call is made: identity falls back to Crossref, DataCite, the arXiv
API or Europe PMC and the deviation is logged in `lit/search-log-C06.jsonl`
**Constraints**: as RP-058 (open access, quotes < 15 words, no git writes, no `.specify/feature.json`, writes only in
three C06 lit files and this directory, Phase B after "proceed")
**Scale/Scope**: 1 reason, 6 distinct candidate works (7 records), possibly 6 no-direct queries

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; scholarly registries only; no personal data |
| V Evidence-backed delivery | PASS (adapted): every merge verified; drops and redundancy exclusions logged |
| VI Honest claims | PASS: code/text studies labelled indirect; music studies direct only on a measured locator; repository work excluded |
| VII License/provenance | PASS: PDFs outside git with sha256 |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-059-c06-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C06.json              reason C06-R2 only
docs/lab/paper/evidence/literature/search-log-C06.jsonl  appended
docs/lab/paper/evidence/literature/screening-C06.csv     appended
docs/pdf/                                cached PDFs (gitignored)
```
**Structure Decision**: single writer; RP-058..RP-061 edit `C06.json` serially in one session, one reason object each.

## Complexity Tracking
None.
