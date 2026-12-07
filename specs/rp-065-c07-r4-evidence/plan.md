# Implementation Plan: Evidence C07-R4 (refused proposals leave accepted state unchanged)

**Branch**: `research/paper` (Spec Kit dir `rp-065-c07-r4-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-065-c07-r4-evidence/spec.md`

## Summary
Confirm C07-R4 meets its target (4 counted against a ledger baseline of 2; 2 direct: SeraEdit, IteraSong), keep
Haerder-Reuter and Berenson as partial, verify that the note and argument note carry the round-2 "accept with note"
points (derivative of R1/R2; SeraEdit's 183-fingerprint measurement shared with R2; IteraSong pre-mutation), check the
contrary list for true duplicates (the two Gray 1981 entries are distinct and stay), and concede the completion cost.
Research data only.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`); JSON/JSONL/CSV research files
**Primary Dependencies**: none required (no candidate, no search)
**Storage**: `docs/lab/paper/evidence/literature/C07.json` (reason C07-R4), `lit/search-log-C07.jsonl`
**Testing**: Python -I validators: JSON parses; C07-R4 >= 3 counted, >= 1 direct; no contrary entry duplicates both work_key and locator of another; argument_note <= 4 sentences and names the derivative status and the completion cost
**Target Platform**: research worktree `.claude/worktrees/research-paper` (branch research/paper; the shared checkout `C:/GIT/MidiGenesis` was used before the owner moved research there on 2026-12-03; no git writes)
**Project Type**: research documentation (doc/research-only: no native build, no ctest)
**Performance Goals**: n/a
**Constraints**: writes only in the lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 6 links (4 counted), 4 contrary entries

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no outbound access needed |
| V Evidence-backed delivery | PASS (adapted): counts checked against the matrix |
| VI Honest claims | PASS: derivative status and shared measurement stated; completion cost conceded |
| VII License/provenance | PASS: no new PDFs |
| Native build gates | N/A |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-065-c07-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/evidence/literature/C07.json              reason C07-R4 only (note clause on the Gray entries; argument_note if non-compliant)
docs/lab/paper/evidence/literature/search-log-C07.jsonl  file-check line tagged C07-R4
```
**Structure Decision**: edit only C07-R4; other reasons are edited sequentially by the same worker.

## Complexity Tracking
None.
