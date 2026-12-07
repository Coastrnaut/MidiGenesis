# Implementation Plan: Evidence C03-R2 (explicit parameters are followed)

**Branch**: `research/paper` (Spec Kit dir `rp-047-c03-r2-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-047-c03-r2-evidence/spec.md`

## Summary
No scout candidates exist for C03-R2. Run a targeted, logged search for a study that measures adherence of a
structural parameter (form, length, repetition, phrase structure) in a training-free procedural generator; add a
verified link if one is found, otherwise record a `no_direct_search` trail (>= 6 queries, OpenAlex + Crossref). Keep
the four counted links and refresh the argument note. Research data only.

## Technical Context
**Language/Version**: Python 3 stdlib (`-I`) for queries and checks; JSON/JSONL/CSV
**Primary Dependencies**: OpenAlex (bearer header from key file; `select=`, `per-page<=10`), Crossref, arXiv PDF host
**Storage**: `lit/C03.json` (reason C03-R2), `lit/search-log-C03.jsonl`, `lit/screening-C03.csv`; PDFs in `docs/pdf/`
**Testing**: Python -I validators: C03-R2 >= 3 counted full-text links, >= 1 direct; either a new verified link or a
`no_direct_search` list with >= 6 queries over >= 2 sources, each also in the search log; argument_note <= 4 sentences
**Target Platform**: Windows shared checkout (no git writes)
**Project Type**: research documentation (no native build, no ctest)
**Performance Goals**: <= 15 OpenAlex searches for this reason (share of the 60-per-worker limit)
**Constraints**: open access only; quotes < 15 words; OpenAlex key as bearer header only, never printed, logged or stored; <= 15 OpenAlex searches for this reason; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 4 existing links, 0 candidates, 1 gap search

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: registries only; key as header, never printed or stored |
| V Evidence-backed delivery | PASS (adapted): every query logged; any new link verified and left unreviewed |
| VI Honest claims | PASS: gap documented instead of padded |
| VII License/provenance | PASS: PDFs outside git, sha256 and source URL |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-047-c03-r2-evidence/  spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
docs/lab/paper/evidence/literature/C03.json              reason C03-R2 only
docs/lab/paper/evidence/literature/search-log-C03.jsonl  gap-search queries
docs/lab/paper/evidence/literature/screening-C03.csv     screened hits
```
**Structure Decision**: same per-claim file as RP-046/048/049; edits are sequential, one reason at a time.

## Complexity Tracking
None.
