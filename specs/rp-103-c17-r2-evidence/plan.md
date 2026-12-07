# Implementation Plan: Evidence C17-R2 (RP-103)

**Branch**: `research/paper` (Spec Kit dir `rp-103-c17-r2-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-103-c17-r2-evidence/spec.md`

## Summary
Screen the 5 scout entries for C17-R2: skip both Hooked 2013 entries (the work was dropped in revision 2), verify and
merge Van Balen et al. 2013, Agres et al. 2016 and Kaneshiro et al. 2017 into `links` (indirect, music domain, pending
re-review); rewrite the `argument_note` keeping the Huron corrections, the Van Balen non-independence and the
non-monotonic repetition concession. No `no_direct_search` (1 counted direct link). Research only; umbrella pipeline of
`specs/rp-001-evidence-round2`.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (Frontiers DOI) and DataCite (Zenodo DOI),
HAL record page for Agres et al.; `pdftotext` or equivalent for reading
**Storage**: `docs/lab/paper/evidence/literature/C17.json`, `lit/search-log-C17.jsonl`, `lit/screening-C17.csv`; PDFs in `docs/pdf/`
(`ismir2013-vanbalen-chorus-features.pdf`, `agres2016-trance-repetition.pdf`, `kaneshiro2017-fpsyg-shazam.pdf` present)
**Testing**: JSON parses; [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (branch research/paper, Windows; owner rule 2026-12-03); PDF cache stays in the shared `C:/GIT/MidiGenesis/docs/pdf/`
**Project Type**: research documentation feature (no native build)
**Performance Goals**: n/a; OpenAlex calls for the whole C17 package <= 60
**Constraints**: open access only; quotes < 15 words; no git writes; no `.specify/feature.json`; writes only in the
three C17 lit files and this directory; Phase B only after "proceed" and after RP-102's write (serial writer)
**Scale/Scope**: 1 reason, 5 scout entries (4 works), up to 3 merges

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; scholarly registries only; no personal data |
| V Evidence-backed delivery | PASS (adapted): each merge verified; skips and drops logged; trace table kept |
| VI Honest claims | PASS: previously dropped work not re-merged; correlational nature and non-independence stated; counted links only for closure |
| VII License/provenance | PASS: PDFs outside git with sha256; quotes < 15 words |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-103-c17-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
├── trace.md            (Phase B)
└── tasks.md
```
### Research artifacts touched (repository)
```text
docs/lab/paper/evidence/literature/C17.json              reason C17-R2: links, argument_note, note
docs/lab/paper/evidence/literature/search-log-C17.jsonl  identity lookups (notes tag RP-103)
docs/lab/paper/evidence/literature/screening-C17.csv     5 decisions
docs/pdf/                                cached PDFs (read; re-fetch only on hash mismatch)
```
**Structure Decision**: edit only the C17-R2 object inside `C17.json`; runs after RP-102, before RP-104.

## Complexity Tracking
None.
