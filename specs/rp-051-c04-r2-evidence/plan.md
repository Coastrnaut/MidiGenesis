# Implementation Plan: Evidence C04-R2 (an explicit upstream plan improves downstream roles)

**Branch**: none (research ledger task RP-051; Spec Kit dir `rp-051-c04-r2-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-051-c04-r2-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the 4 scout-llm candidates for C04-R2 (Self-Planning Code Generation, MapCoder, CodePlan, Scalable Multi-Robot
Collaboration / HMAS), merge the verified ones as indirect links with the plan's author and call cost stated, apply the
round-2 Whole-Song qualification ("by analogy"; chord and accompaniment ILS only), narrow the "untested" clause if HMAS
verifies, and close the direct-link question with a `no_direct_search` trail of at least 6 logged music queries over
2 or more sources. No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and keyed JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key from file), Crossref (plain User-Agent `MidiGenesis-research/0.1`),
cached PDFs in `docs/pdf/`, `pdftotext` (available in the Git Bash toolchain)
**Storage**: `docs/lab/paper/evidence/literature/C04.json` (reason C04-R2 only), `lit/search-log-C04.jsonl`, `lit/screening-C04.csv`
**Testing**: quickstart checks; `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes)
**Project Type**: research documentation (evidence feature)
**Performance Goals**: about 4 identity calls plus at least 4 new no-direct queries (2 already logged)
**Constraints**: open access only; quotes < 15 words; no provider spend; write scope = 3 lit files; wait for "proceed"
**Scale/Scope**: 1 reason, 4 candidates, 1 argument note, 1 no-direct trail

No NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: registry calls only; key as bearer header; no personal data |
| Evidence-backed delivery | PASS: identity, hash and locator checked before merge |
| Honest claims | PASS: all candidates indirect; extra calls conceded; no-direct trail recorded rather than padding |
| License / provenance | PASS: PDFs gitignored with sha256 |
| Research does not implement | PASS: no product files or MG IDs |
| Native build gates | N/A: research-only |

Post-design re-check: PASS.

## Project Structure
### Documentation (this feature)
```text
specs/rp-051-c04-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C04.json  (C04-R2: links, revised_text, argument_note, no_direct_search)
docs/lab/paper/evidence/literature/search-log-C04.jsonl  docs/lab/paper/evidence/literature/screening-C04.csv
```
**Structure Decision**: umbrella pipeline; keyed edits to C04-R2 only (siblings edit other reasons of the same file).

## Complexity Tracking
None.
