# Implementation Plan: Evidence C14-R4 (unknown metric values need explicit treatment)

**Branch**: `research/paper` (Spec Kit dir `rp-093-c14-r4-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-093-c14-r4-evidence/spec.md`

## Summary
Verify the three scout-eval candidates for C14-R4 (Bussemaker et al. 2024 AIAA, Shadbahr et al. 2023 Communications
Medicine, Emmanuel et al. 2021 Journal of Big Data) and merge those that pass into `links` (revision 3,
`merged_from: "scout-eval"`, `music_domain: false`); drop Emmanuel et al. as redundant unless it adds a finding beyond
Sterne et al. Run and log a direct-evidence search plus at least one contrary query (>= 6 queries across >= 2 sources,
tagged RP-093); add a one-line `no_direct_search` if none is found. Rewrite the argument note to follow from counted or
newly merged links and state its limits (no music ranking study; no X experiment on unknown values).

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (`User-Agent: MidiGenesis-research/0.1`), arXiv PDF host (>= 3 s, 60 s on 429), `pdftotext`
**Storage**: `docs/lab/paper/evidence/literature/C14.json`, `lit/search-log-C14.jsonl`, `lit/screening-C14.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C14-R4 keeps 3 counted links; merged items carry revision 3, merged_from, music_domain and a matching sha256; >= 6 RP-093 queries across >= 2 sources incl. >= 1 contrary query; argument_note <= 4 sentences
**Target Platform**: Windows shared checkout `C:/GIT/MidiGenesis` (no git writes)
**Project Type**: research documentation (doc/research-only: no native build)
**Performance Goals**: n/a (shared <= 60 OpenAlex searches; R4 budget about 10)
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 3 counted links, 3 candidates, 1 direct search

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; scholarly registries only; key never printed |
| V Evidence-backed delivery | PASS (adapted): merge only after identity, hash and locator checks; unreviewed until re-review |
| VI Honest claims | PASS: analogy-only support stated; no X experiment claimed; contrary search logged |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-093-c14-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched (Phase B)
```text
docs/lab/paper/evidence/literature/C14.json              reason C14-R4 only (links, contrary if found, argument_note, no_direct_search)
docs/lab/paper/evidence/literature/search-log-C14.jsonl  verification, direct and contrary queries, tagged RP-093
docs/lab/paper/evidence/literature/screening-C14.csv     candidate rows and examined near-misses
docs/pdf/arxiv-2504.08721.pdf, shadbahr2023-commmed.pdf, emmanuel2021-jbigdata.pdf   cached (present)
```
**Structure Decision**: edit only C14-R4; worked last of the four evidence features, never concurrently.

## Complexity Tracking
None.
