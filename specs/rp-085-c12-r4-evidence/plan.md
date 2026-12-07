# Implementation Plan: Evidence C12-R4 (RP-085)

**Branch**: `research/paper` (Spec Kit dir `rp-085-c12-r4-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-085-c12-r4-evidence/spec.md`

## Summary
Verify and merge the four scout-sys candidates for C12-R4: two false-success studies (misreported termination), one
budget-truncation study (quality of forced partial answers) and Budget Boundary Effects (verification reused from
RP-082). Rewrite the `argument_note`; counted baseline (4 links, 2 direct) already meets the acceptance.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV
**Primary Dependencies**: OpenAlex (bearer header only), Crossref (LNCS DOI), arXiv direct PDF only if cache missing;
`pdftotext` or equivalent
**Storage**: `docs/lab/paper/evidence/literature/C12.json`, `lit/search-log-C12.jsonl`, `lit/screening-C12.csv`; PDFs in `docs/pdf/`;
audit trace `specs/rp-085-c12-r4-evidence/verification.md`
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: shared checkout (Windows)
**Project Type**: research documentation feature
**Performance Goals**: n/a; OpenAlex budget shared (<= 60)
**Constraints**: as RP-082; Phase B after "proceed" and after RP-084's edit
**Scale/Scope**: 1 reason, 4 candidates

Pre-check during planning (read-only): all 4 cached PDFs exist with matching sha256; the LNCS paper is cached as its
arXiv v1 (arxiv-2603.03116, different title).

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS |
| V Evidence-backed delivery | PASS (adapted) |
| VI Honest claims | PASS: transfer limits (agent self-report vs caller stop reasons; benchmark evaluation) recorded |
| VII License/provenance | PASS |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-085-c12-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
├── verification.md   (Phase B audit trace)
└── tasks.md
docs/lab/paper/evidence/literature/C12.json  search-log-C12.jsonl  screening-C12.csv   (C12-R4 only)
```
**Structure Decision**: edit only the C12-R4 object; last in the serial order.

## Complexity Tracking
None.
