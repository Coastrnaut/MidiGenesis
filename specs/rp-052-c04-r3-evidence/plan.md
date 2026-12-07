# Implementation Plan: Evidence C04-R3 (critics that bring independent information expose errors)

**Branch**: none (research ledger task RP-052; Spec Kit dir `rp-052-c04-r3-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-052-c04-r3-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the 3 scout-hci candidates for C04-R3 (LLM Critics Help Catch LLM Bugs; Self-critiquing models for assisting
human evaluators; Who Validates the Validators? / EvalGen), merge the verified ones as indirect links that state the
method each adds (trained critic, human-assisting critique, evaluator alignment), keep the reviewed argument note
sound while naming the new links, and record that no music critic study was found. The reason already meets 3 links
and 1 direct. No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key from file), Crossref, cached PDFs in `docs/pdf/`, `pdftotext`
**Storage**: `docs/lab/paper/evidence/literature/C04.json` (reason C04-R3 only), `lit/search-log-C04.jsonl`, `lit/screening-C04.csv`
**Testing**: quickstart checks; `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes)
**Project Type**: research documentation (evidence feature, P2)
**Performance Goals**: about 3 identity calls; 1-2 music-critic confirmation queries
**Constraints**: open access only; quotes < 15 words; no provider spend; write scope = 3 lit files; wait for "proceed"
**Scale/Scope**: 1 reason, 3 candidates, 1 argument note

No NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: registry calls only; key as bearer header |
| Evidence-backed delivery | PASS: identity, hash and locator checked before merge |
| Honest claims | PASS: human-assisting critics labelled as such; Olausson label mismatch reported, not hidden |
| License / provenance | PASS: PDFs gitignored with sha256 |
| Research does not implement | PASS |
| Native build gates | N/A: research-only |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-052-c04-r3-evidence/  spec.md plan.md research.md data-model.md quickstart.md contracts/merge-record.md
                               checklists/ tasks.md
docs/lab/paper/evidence/literature/C04.json (C04-R3 links, argument_note)  search-log-C04.jsonl  screening-C04.csv
```
**Structure Decision**: umbrella pipeline; keyed edits to C04-R3 only.

## Complexity Tracking
None.
