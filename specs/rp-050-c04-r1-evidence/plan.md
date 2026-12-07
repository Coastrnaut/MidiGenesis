# Implementation Plan: Evidence C04-R1 (role prompts partition a task)

**Branch**: none (research ledger task RP-050; Spec Kit dir `rp-050-c04-r1-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-050-c04-r1-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the 9 C04-R1 scout entries (7 distinct works: AI Chains, AI Song Contest, Novice-AI Music Co-Creation, Personas
in system prompts, AgentVerse; plus Scaling Agent Systems and Single-or-Multi, each offered by both scout-llm and
scout-contra), merge each into `links` or `contrary` of C04-R1 by its bearing, apply the round-2 SPP wording fix to the
argument note, and log every check. The reason already has 4 counted links and 1 direct link; the work adds method
diversity and records the budget-matched contrary evidence honestly. No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) one-liners for hashing and JSON edits; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key from file, never printed), Crossref (plain User-Agent), cached PDFs in
`docs/pdf/` (gitignored); text extraction with `pdftotext` if present, else Python reading of the PDF text layer
**Storage**: `docs/lab/paper/evidence/literature/C04.json`, `lit/search-log-C04.jsonl`, `lit/screening-C04.csv`
**Testing**: quickstart checks (counts, hashes, sentence count, write scope) and
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` (no product change)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes; lead commits)
**Project Type**: research documentation (evidence feature)
**Performance Goals**: at most ~15 OpenAlex/Crossref calls for this reason; arXiv only if a PDF is missing (>= 3 s apart)
**Constraints**: open access only; quotes < 15 words; no provider spend; no edits outside the 3 lit files; another
agent edits `lit/C04.json` until the lead says "proceed"
**Scale/Scope**: 1 reason, 9 scout entries (7 distinct works), 1 argument note

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: outbound only to scholarly registries the worker brief allows; key as bearer header; no personal data |
| Evidence-backed delivery | PASS: each merge needs identity, cached hash, locator read; scout entries are leads, not evidence |
| Honest claims | PASS: contrary results kept as contrary; directness per umbrella definition; nothing counted before re-review |
| License / provenance | PASS: PDFs stay in gitignored `docs/pdf/` with sha256 and source URL; short quotes only |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only (no native build) |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-050-c04-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C04.json            reason C04-R1 only (links, contrary, argument_note)
docs/lab/paper/evidence/literature/search-log-C04.jsonl  one line per verification query
docs/lab/paper/evidence/literature/screening-C04.csv     one row per candidate decision
docs/pdf/                               cached PDFs (already present; gitignored)
```
**Structure Decision**: reuse the umbrella pipeline; this feature edits only reason C04-R1 within `lit/C04.json` and
appends to the shared C04 log and screening file. Sibling features RP-051..RP-053 edit other reasons of the same file,
so edits are applied as keyed JSON updates, one reason at a time.

## Complexity Tracking
None.
