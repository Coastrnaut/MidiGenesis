# Implementation Plan: Evidence C12-R1 (RP-082)

**Branch**: `research/paper` (Spec Kit dir `rp-082-c12-r1-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-082-c12-r1-evidence/spec.md`

## Summary
Verify and merge the six scout-sys candidates for C12-R1 and the scout-contra item (Do NOT Think That Much, contrary
only), rewrite the reason's `argument_note` from counted and merged links, and keep the counted baseline (4 links,
1 direct: L1) intact. No `no_direct_search` is needed. Budget Boundary Effects (arxiv:2609.38699) is verified once
here and reused by RP-085. Research only; the umbrella pipeline of `specs/rp-001-evidence-round2` is reused with the
lead's standing decisions (LLM-application directness for C12, `docs/pdf` cache, `music_domain` on every merge).

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (`MidiGenesis-research/0.1` UA), arXiv
direct PDF only if a cached file is missing (>= 3 s spacing, 60 s on 429); `pdftotext` or equivalent for reading
**Storage**: `docs/lab/paper/evidence/literature/C12.json`, `lit/search-log-C12.jsonl`, `lit/screening-C12.csv`; PDFs in `docs/pdf/`
(gitignored); audit trace `specs/rp-082-c12-r1-evidence/verification.md`
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md) checks; [quickstart.md](quickstart.md);
optional `ctest --preset windows-msvc-release -R "^(governance|docs)\."` by the lead
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation feature
**Performance Goals**: n/a; OpenAlex calls shared by the C12 package, at most 60
**Constraints**: open access only; quotes < 15 words; no git writes; no `.specify/feature.json`; writes only in the
three C12 lit files and this directory; Phase B only after the lead's "proceed"; serial edit order R1 → R4
**Scale/Scope**: 1 reason, 7 candidates (6 support candidates, 1 contrary)

Pre-check during planning (read-only): all 7 cached PDFs exist in `docs/pdf/` and their sha256 equals the scout's
`cache_sha256`. Three published works (CoIn, HPCA 2026, EMNLP 2023) are cached as their arXiv versions; the
preprint/published pair rule applies.

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries allowed by the brief; no personal data |
| V Evidence-backed delivery | PASS (adapted): each merged item verified (identity, sha256, locator); drops logged |
| VI Honest claims | PASS: review labels win; counted vs merged reported separately; contrary evidence merged and conceded |
| VII License/provenance | PASS: PDFs outside git with sha256; quotes < 15 words |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-082-c12-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
├── verification.md   (Phase B audit trace)
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C12.json              reason C12-R1: links, contrary, argument_note
docs/lab/paper/evidence/literature/search-log-C12.jsonl  appended verification queries (notes tag RP-082)
docs/lab/paper/evidence/literature/screening-C12.csv     appended decisions (claim_reason C12-R1)
docs/pdf/                                cached PDFs (read-only check)
```
**Structure Decision**: edit only the C12-R1 object in `C12.json`; RP-083..RP-085 edit the other reasons afterwards,
serially, so there is one writer at a time.

## Complexity Tracking
None.
