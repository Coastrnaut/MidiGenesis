# Implementation Plan: Evidence C14-R3 (one elite per behaviour region returns diverse alternatives)

**Branch**: `research/paper` (Spec Kit dir `rp-092-c14-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-092-c14-r3-evidence/spec.md`

## Summary
Verify the two scout-eval candidates for C14-R3 (Kulesza and Taskar 2012 DPPs; Neumann et al. 2019 GECCO evolutionary
diversity optimization) and merge those that pass into `links` (revision 3, `merged_from: "scout-eval"`,
`music_domain: false`), as groups independent of the overlapping MAP-Elites/QD authors. Run and log a direct-evidence
search (>= 6 queries, >= 2 sources, tagged RP-092) for niche or redundancy-aware selection tested on symbolic music or
LLM music generation; if none is found, add a one-line `no_direct_search`. Rewrite the argument note to follow from
counted or newly merged links, state the author overlap, concede measure validity and say X7 did not test this filter.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (`User-Agent: MidiGenesis-research/0.1`), arXiv PDF host (>= 3 s, 60 s on 429), `pdftotext`
**Storage**: `docs/lab/paper/evidence/literature/C14.json`, `lit/search-log-C14.jsonl`, `lit/screening-C14.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C14-R3 keeps 3 counted links; merged items carry revision 3, merged_from, music_domain and a matching sha256; no_direct_search is one line and the log holds >= 6 RP-092 queries across >= 2 sources; argument_note <= 4 sentences
**Target Platform**: Windows shared checkout `C:/GIT/MidiGenesis` (no git writes)
**Project Type**: research documentation (doc/research-only: no native build)
**Performance Goals**: n/a (shared <= 60 OpenAlex searches across RP-090..RP-093; R3 budget about 10)
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 4 existing links (3 counted), 2 candidates, 1 direct search

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; scholarly registries only; key never printed |
| V Evidence-backed delivery | PASS (adapted): merge only after identity, hash and locator checks; unreviewed until re-review |
| VI Honest claims | PASS: no music support implied; author overlap and measure dependence conceded; X7 scope stated |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-092-c14-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched (Phase B)
```text
docs/lab/paper/evidence/literature/C14.json              reason C14-R3 only (links, argument_note, no_direct_search)
docs/lab/paper/evidence/literature/search-log-C14.jsonl  verification and direct-search queries, tagged RP-092
docs/lab/paper/evidence/literature/screening-C14.csv     candidate rows and examined near-misses
docs/pdf/arxiv-1207.6083.pdf, arxiv-1811.06804.pdf   cached (present)
```
**Structure Decision**: edit only C14-R3; worked after RP-091 in the same session, never concurrently.

## Complexity Tracking
None.
