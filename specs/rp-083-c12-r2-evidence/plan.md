# Implementation Plan: Evidence C12-R2 (RP-083)

**Branch**: `research/paper` (Spec Kit dir `rp-083-c12-r2-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-083-c12-r2-evidence/spec.md`

## Summary
Verify and merge the three scout-sys candidates for C12-R2 (multi-tenant LLM serving isolation), rewrite the
`argument_note` from counted and merged links, and report counted 2 + merged N honestly: closure (3 counted, 1 direct)
waits for the lead's re-review. A one-line `no_direct_search` is added only if no candidate verifies as direct.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer header only), Crossref, arXiv direct PDF only if cache missing (>= 3 s,
60 s on 429); `pdftotext` or equivalent
**Storage**: `docs/lab/paper/evidence/literature/C12.json`, `lit/search-log-C12.jsonl`, `lit/screening-C12.csv`; PDFs in `docs/pdf/`;
audit trace `specs/rp-083-c12-r2-evidence/verification.md`
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation feature
**Performance Goals**: n/a; OpenAlex budget shared with the C12 package (<= 60)
**Constraints**: open access only; quotes < 15 words; no git writes; no `.specify/feature.json`; writes only in the
three C12 lit files and this directory; Phase B after "proceed", after RP-082's edit
**Scale/Scope**: 1 reason, 3 candidates (all arXiv preprints)

Pre-check during planning (read-only): all 3 cached PDFs exist in `docs/pdf/` with matching sha256.

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; registries only; no personal data |
| V Evidence-backed delivery | PASS (adapted): identity, sha256, locator per item; drops logged |
| VI Honest claims | PASS: counted vs merged separated; settings (simulator, testbed) stated; benign-user throttling conceded |
| VII License/provenance | PASS: PDFs outside git with sha256; quotes < 15 words |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-083-c12-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
├── verification.md   (Phase B audit trace)
└── tasks.md
docs/lab/paper/evidence/literature/C12.json  search-log-C12.jsonl  screening-C12.csv   (C12-R2 only)
```
**Structure Decision**: edit only the C12-R2 object; serial order R1 → R2 → R3 → R4.

## Complexity Tracking
None.
