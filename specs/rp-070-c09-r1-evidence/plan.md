# Implementation Plan: Evidence C09-R1 (RP-070)

**Branch**: `research/paper` (Spec Kit dir `rp-070-c09-r1-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-070-c09-r1-evidence/spec.md`

## Summary
Verify the two C09-R1 candidates (Mohan et al. 2018, CrashMonkey, from scout-repro; Rebello et al. 2020, fsync
failures, from scout-contra) and merge both into C09-R1 `contrary` with bearings; keep the 3 counted links; rewrite the
`argument_note` to keep the round-2 corrections (NTFS, WAL) and add the Rebello concession; run and log >= 6 no-direct
queries and add a one-line `no_direct_search`. Research only; umbrella pipeline of `specs/rp-001-evidence-round2`.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (`MidiGenesis-research/0.1` UA), USENIX
proceedings pages, arXiv direct PDF only if a re-fetch is needed (>= 3 s spacing, 60 s on 429); `pdftotext` or
equivalent for reading
**Storage**: `docs/lab/paper/evidence/literature/C09.json`, `lit/search-log-C09.jsonl`, `lit/screening-C09.csv`; PDFs in `docs/pdf/`
(gitignored; `repro-crashmonkey-1810.02904.pdf`, `usenix-atc20-rebello.pdf` present)
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation feature (no native build, no ctest required)
**Performance Goals**: n/a; OpenAlex calls for the whole C09 package <= 60
**Constraints**: open access only; quotes < 15 words; no git writes; no `.specify/feature.json`; writes only in the
three C09 lit files and this directory; Phase B only after the lead's "proceed"; serial writer order RP-070 → RP-073
**Scale/Scope**: 1 reason, 2 candidates (both contrary), >= 6 no-direct queries

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries allowed by the worker brief; no personal data |
| V Evidence-backed delivery | PASS (adapted): each merged item verified (identity, sha256, locator); drops logged |
| VI Honest claims | PASS: candidates that limit the reason go to `contrary`, not padded into `links`; directness by umbrella definition |
| VII License/provenance | PASS: PDFs stay outside git with sha256; quotes < 15 words |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-070-c09-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C09.json              reason C09-R1: contrary, argument_note, no_direct_search
docs/lab/paper/evidence/literature/search-log-C09.jsonl  appended queries (notes tag RP-070)
docs/lab/paper/evidence/literature/screening-C09.csv     appended decisions
docs/pdf/                                cached PDFs (read; re-fetch only on hash mismatch)
```
**Structure Decision**: edit only the C09-R1 object inside `C09.json`; RP-071..RP-073 follow serially (single writer).

## Complexity Tracking
None.
