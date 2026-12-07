# Implementation Plan: Evidence C07-R2 (atomic commit avoids partial changes)

**Branch**: `research/paper` (Spec Kit dir `rp-063-c07-r2-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-063-c07-r2-evidence/spec.md`

## Summary
Keep C07-R2's 4 counted links (1 direct: SeraEdit) with IteraSong partial; run a bounded, logged search (>= 6 queries,
>= 2 sources) for a direct music, DAW or score-editor study of crash-time or mid-commit partial changes; add a
`no_direct_search` record if none is found; add the C09 non-independence clause to the reason's note; and keep or
minimally revise the argument note so it states the in-memory limit. Research data only; no product code.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`); JSON/JSONL/CSV research files
**Primary Dependencies**: OpenAlex (bearer key file, header only, never printed, logged or put in a URL; on HTTP 429 no keyless call, Crossref/DataCite/arXiv/Europe PMC instead, `select=`, `per-page<=10`), Crossref (`User-Agent: MidiGenesis-research/0.1`), WebSearch; arXiv PDFs only via known IDs (>= 3 s, 60 s on 429)
**Storage**: `docs/lab/paper/evidence/literature/C07.json` (reason C07-R2), `lit/search-log-C07.jsonl`, `lit/screening-C07.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C07-R2 >= 3 counted full-text links, >= 1 direct; >= 6 new R2-tagged log lines across >= 2 sources; `no_direct_search` present if no direct crash study; argument_note <= 4 sentences
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03; no git writes)
**Project Type**: research documentation (doc/research-only: no native build, no ctest)
**Performance Goals**: n/a (<= 60 OpenAlex searches per worker across RP-062..RP-065; this feature budgets <= 10)
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 5 links (4 counted), 0 candidates, 1 bounded search

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: outbound only to scholarly registries; key never printed |
| V Evidence-backed delivery | PASS (adapted): absence claim backed by a logged query trail; any new link verified |
| VI Honest claims | PASS: in-memory limit and IteraSong's undefined metric stated; no padding |
| VII License/provenance | PASS: PDFs outside git with sha256; short quotes only |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-063-c07-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/evidence/literature/C07.json              reason C07-R2 only (note, argument_note, no_direct_search, any new link)
docs/lab/paper/evidence/literature/search-log-C07.jsonl  bounded crash-search queries appended (notes tag "C07-R2")
docs/lab/paper/evidence/literature/screening-C07.csv     one row per screened hit
```
**Structure Decision**: edit only C07-R2; other reasons are edited sequentially by the same worker.

## Complexity Tracking
None.
