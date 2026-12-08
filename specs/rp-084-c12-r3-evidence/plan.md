# Implementation Plan: Evidence C12-R3 (RP-084)

**Branch**: `research/paper` (Spec Kit dir `rp-084-c12-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-084-c12-r3-evidence/spec.md`

## Summary
Verify and merge the six scout-sys candidates for C12-R3: three LLM-agent duplicate-execution studies (expected
direct, support plus contrary on idempotency keys), one systems study of retry-sustained outages, one LLM provider
outage study and one incident study favouring back-off retry (expected contrary). Rewrite the `argument_note` to
answer the idempotent-retry alternative. Counted links stay 4 (0 direct); direct links merged here are reported
"pending re-review"; a one-line `no_direct_search` only if none verifies as direct.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV
**Primary Dependencies**: OpenAlex (bearer header only), Crossref (ICPE DOI), USENIX open-access proceedings page (OSDI
2022), arXiv direct PDF only if cache missing; `pdftotext` or equivalent
**Storage**: `docs/lab/paper/evidence/literature/C12.json`, `lit/search-log-C12.jsonl`, `lit/screening-C12.csv`; PDFs in `docs/pdf/`;
audit trace `specs/rp-084-c12-r3-evidence/verification.md`
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: shared checkout (Windows)
**Project Type**: research documentation feature
**Performance Goals**: n/a; OpenAlex budget shared (<= 60)
**Constraints**: as RP-082; Phase B after "proceed" and after RP-083's edit
**Scale/Scope**: 1 reason, 6 candidates

Pre-check during planning (read-only): all 6 cached PDFs exist in `docs/pdf/` with matching sha256; the ICPE paper
is cached as its arXiv version (arxiv-2501.12469).

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: registries only; no personal data |
| V Evidence-backed delivery | PASS (adapted): identity, sha256, locator; drops logged |
| VI Honest claims | PASS: contrary findings (idempotency keys, back-off retry) merged and answered; no-LLM studies not labelled direct |
| VII License/provenance | PASS |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-084-c12-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
├── verification.md   (Phase B audit trace)
└── tasks.md
docs/lab/paper/evidence/literature/C12.json  search-log-C12.jsonl  screening-C12.csv   (C12-R3 only)
```
**Structure Decision**: edit only the C12-R3 object; serial order R1 → R4.

## Complexity Tracking
None.
