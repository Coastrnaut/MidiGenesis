# Implementation Plan: Evidence C09-R3 (RP-072)

**Branch**: `research/paper` (Spec Kit dir `rp-072-c09-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-072-c09-r3-evidence/spec.md`

## Summary
Confirm that no scout candidate targets C09-R3 (all eight `scout-*` directories), confirm that the current
`argument_note` meets the round-2 review (MOODS supports R2 and R3 from one design; local-first concession;
per-pattern / per-operator scope; <= 4 sentences; counted links only) and edit only if a point is missing. Add the
SHARP dual-use remark only if it fits; otherwise record it for the lead. No merge, no new search.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for JSON reads and checks
**Primary Dependencies**: `lit/C09.json`, `claim-evidence-matrix.csv`, `lit/review-round2-C07-C08-C09-C20.json`,
`lit/candidates/scout-*/`
**Storage**: `docs/lab/paper/evidence/literature/C09.json` (C09-R3 `argument_note` only, if needed)
**Testing**: [contracts/note-check.md](contracts/note-check.md); [quickstart.md](quickstart.md)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation feature (no native build)
**Performance Goals**: n/a; 0 network calls expected
**Constraints**: no link removed; no git writes; no `.specify/feature.json`; Phase B only after "proceed"; serial writer
after RP-071
**Scale/Scope**: 1 reason, 0 candidates, 1 note check

## Constitution Check
| Principle | Status |
|---|---|
| V Evidence-backed delivery | PASS: note checked against counted links and the review file |
| VI Honest claims | PASS: non-independence of shared sources disclosed; merge difficulty conceded |
| II / VII Offline, privacy, provenance | PASS: no outbound calls needed |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-072-c09-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/note-check.md
├── checklists/requirements.md
└── tasks.md
docs/lab/paper/evidence/literature/C09.json   C09-R3 argument_note (edit only if a review point is missing)
```
**Structure Decision**: read-mostly feature; any edit confined to the C09-R3 object.

## Complexity Tracking
None.
