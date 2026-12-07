# Implementation Plan: Evidence C14-R2 (nondominated set versus one weighted-sum point)

**Branch**: `research/paper` (Spec Kit dir `rp-091-c14-r2-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-091-c14-r2-evidence/spec.md`

## Summary
Verify four candidates for C14-R2: two supporting (Chen and Li 2023 TOSEM; Emmerich and Deutz 2018 Natural Computing,
from `scout-eval/C14-X7-context.json`) merged into `links`, and two contrary (Xin et al. 2022 NeurIPS; Golovin and
Zhang 2020 ICML, from `scout-contra/C14.json`) merged into `contrary`, each with revision 3, `merged_from` and
`music_domain: false`. Keep the 3 counted links (Akhter direct by review label, Freitas and Guimaraes, Kapoor). Rewrite
the argument note so it answers the scalarization objections by scope (one fixed weighting) and states X7 honestly
(median 8 of 10 nondominated; 0.68 vs random 0.70). Research data only; ends awaiting re-review.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (`User-Agent: MidiGenesis-research/0.1`), DataCite for arXiv DOIs, arXiv PDF host (>= 3 s, 60 s on 429), `pdftotext`
**Storage**: `docs/lab/paper/evidence/literature/C14.json`, `lit/search-log-C14.jsonl`, `lit/screening-C14.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C14-R2 keeps 3 counted links; merged items carry revision 3, merged_from, music_domain and a matching sha256; argument_note <= 4 sentences and contains the X7 numbers
**Target Platform**: Windows shared checkout `C:/GIT/MidiGenesis` (no git writes)
**Project Type**: research documentation (doc/research-only: no native build)
**Performance Goals**: n/a (shared <= 60 OpenAlex searches across RP-090..RP-093)
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 3 counted links, 2 existing contrary, 4 candidates (2 supporting, 2 contrary)

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; scholarly registries only; key never printed |
| V Evidence-backed delivery | PASS (adapted): merge only after identity, hash and locator checks; unreviewed until re-review |
| VI Honest claims | PASS: X7 null stated; scalarization objections merged and conceded; Akhter direct label flagged |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-091-c14-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched (Phase B)
```text
docs/lab/paper/evidence/literature/C14.json              reason C14-R2 only (links, contrary, argument_note)
docs/lab/paper/evidence/literature/search-log-C14.jsonl  verification queries, tagged RP-091
docs/lab/paper/evidence/literature/screening-C14.csv     one row per screened candidate
docs/pdf/arxiv-2202.03728.pdf, emmerich2018-natcomp.pdf, arxiv-2209.11379.pdf, pmlr-v119-zhang20i.pdf   cached (present)
```
**Structure Decision**: edit only C14-R2; worked after RP-090 in the same session, never concurrently. Audit trace
tables, if any, stay in this feature directory.

## Complexity Tracking
None.
