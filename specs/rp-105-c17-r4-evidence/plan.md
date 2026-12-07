# Implementation Plan: Evidence C17-R4 (RP-105)

**Branch**: `research/paper` (Spec Kit dir `rp-105-c17-r4-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-105-c17-r4-evidence/spec.md`

## Summary
Verify MusIAC (Guo et al. 2022, scout-music) and merge it into C17-R4 `links` (indirect, music domain, pending
re-review, Herremans group); rewrite the `argument_note` keeping the round-2 density numbers, naming the group
dependence and conceding entanglement and the tonal-tension-only scope; correct the stale reason-level `note` by
appending. No `no_direct_search` (2 counted direct links). Research only; umbrella pipeline of
`specs/rp-001-evidence-round2`.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref (LNCS DOI 10.1007/978-3-031-03789-4_22), OpenAlex W4225570023 (bearer header only),
arXiv direct PDF only for re-fetch (>= 3 s, 60 s on 429); `pdftotext` or equivalent
**Storage**: `docs/lab/paper/evidence/literature/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv`; PDF
`docs/pdf/arxiv-2202.05528.pdf` present
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper, Windows; owner rule 2026-12-03); PDF cache stays in the shared `C:/GIT/MidiGenesis/docs/pdf/`
**Project Type**: research documentation feature (no native build)
**Performance Goals**: n/a
**Constraints**: open access only; quotes < 15 words; no git writes; no `.specify/feature.json`; writes only in the
three C17 lit files and this directory; Phase B after "proceed" and after RP-104's write (serial writer)
**Scale/Scope**: 1 reason, 1 candidate

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: scholarly registries only |
| V Evidence-backed delivery | PASS (adapted): merge verified; trace table kept |
| VI Honest claims | PASS: group dependence stated; approximate separability conceded; counted links only for closure |
| VII License/provenance | PASS: PDF outside git with sha256; quotes < 15 words |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-105-c17-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
├── trace.md            (Phase B)
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C17.json              reason C17-R4: links, argument_note, note
docs/lab/paper/evidence/literature/search-log-C17.jsonl  identity lookups (notes tag RP-105)
docs/lab/paper/evidence/literature/screening-C17.csv     1 decision
```
**Structure Decision**: edit only the C17-R4 object inside `C17.json`; last of the serial C17 writers.

## Complexity Tracking
None.
