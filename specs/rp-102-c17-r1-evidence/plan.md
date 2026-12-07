# Implementation Plan: Evidence C17-R1 (RP-102)

**Branch**: `research/paper` (Spec Kit dir `rp-102-c17-r1-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-102-c17-r1-evidence/spec.md`

## Summary
Verify the two C17-R1 candidates (Medeot et al. 2018, StructureNet, from scout-music, into `links` as direct pending
re-review; Wang et al. 2025, NotaGen, from scout-contra, into `contrary`), align the existing links' directness with the
reviewer labels (Jazz Transformer, Theme Transformer, de Berardinis et al. → indirect), rewrite the `argument_note`
(de Berardinis credited with multi-level structure only; Museformer and NotaGen conceded by scope), run and log >= 6
no-direct queries and add a one-line `no_direct_search`. Research only; umbrella pipeline of
`specs/rp-001-evidence-round2`.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref and DataCite (Zenodo DOI;
`MidiGenesis-research/0.1` UA), ISMIR 2018 proceedings PDF, arXiv direct PDF only for a re-fetch (>= 3 s spacing, 60 s
on 429); `pdftotext` or equivalent for reading
**Storage**: `docs/lab/paper/evidence/literature/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv`; PDFs in `docs/pdf/`
(`ismir2018-medeot-structurenet.pdf`, `arxiv-2502.18008.pdf` present)
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper, Windows; owner rule 2026-12-03); PDF cache stays in the shared `C:/GIT/MidiGenesis/docs/pdf/`
**Project Type**: research documentation feature (no native build; only governance/docs ctest if the lead requires it)
**Performance Goals**: n/a; OpenAlex calls for the whole C17 package <= 60
**Constraints**: open access only; quotes < 15 words; no git writes; no `.specify/feature.json`; writes only in the
three C17 lit files and this directory; Phase B only after the lead's "proceed"; serial writer order RP-102 → RP-105
**Scale/Scope**: 1 reason, 2 candidates (1 support, 1 contrary), 3 directness alignments, >= 6 no-direct queries

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries allowed by the worker brief; no personal data |
| V Evidence-backed delivery | PASS (adapted): each merged item verified (identity, sha256, locator); drops logged; trace table kept |
| VI Honest claims | PASS: counted links only for closure ("counted 3 + merged pending M"); NotaGen recorded as contrary; directness by reviewer labels |
| VII License/provenance | PASS: PDFs stay outside git with sha256; quotes < 15 words; no artist imitation or copied music |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-102-c17-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
├── trace.md            (Phase B: audit trace table)
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C17.json              reason C17-R1: links, contrary, directness, argument_note, no_direct_search
docs/lab/paper/evidence/literature/search-log-C17.jsonl  appended queries (notes tag RP-102)
docs/lab/paper/evidence/literature/screening-C17.csv     appended decisions
docs/pdf/                                cached PDFs (read; re-fetch only on hash mismatch)
```
**Structure Decision**: edit only the C17-R1 object inside `C17.json`; RP-103..RP-105 follow serially (single writer).

## Complexity Tracking
None.
