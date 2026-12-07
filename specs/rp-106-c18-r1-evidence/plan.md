# Implementation Plan: Evidence C18-R1 (shared sound palette as measurable within-collection consistency)

**Branch**: none (research ledger task RP-106; Spec Kit dir `rp-106-c18-r1-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-106-c18-r1-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the one C18-R1 scout entry (Flexer and Schnitzer 2009, SMC, album and artist effects at web scale), merge it
into `links` of C18-R1 if identity, hash and locator check out, confirm that the round-2 reviewer wording is in the
argument note, add the merged evidence and its timbre-only scope to the note, and log every check. The reason already
has 4 counted links and 2 direct; the work adds a large, independent-dataset study. No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) one-liners for hashing and keyed JSON edits; Markdown/JSON/CSV
**Primary Dependencies**: OpenAlex (bearer key from file, never printed), DOI resolution (doi.org) for Zenodo DOIs,
cached PDF in `docs/pdf/` (gitignored), `pdftotext` (present at /mingw64/bin) for locator reading
**Storage**: `docs/lab/paper/evidence/literature/C18.json` (reason C18-R1 only), `lit/search-log-C18.jsonl`, `lit/screening-C18.csv`
**Testing**: quickstart checks (counts, hash, sentence count, write scope) and
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` (no product change)
**Target Platform**: written in the shared checkout `C:/GIT/MidiGenesis`; since the owner rule of 2026-12-03 research files live in the research worktree `.claude/worktrees/research-paper` (branch research/paper); no git writes, the lead commits
**Project Type**: research documentation (evidence feature)
**Performance Goals**: at most ~4 registry calls for this reason; no arXiv fetch expected
**Constraints**: open access only; quotes < 15 words; no provider spend; no edits outside the 3 lit files; another
agent edits `lit/C18.json` until the lead says "proceed"
**Scale/Scope**: 1 reason, 1 scout entry (1 work), 1 argument note

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: outbound only to scholarly registries the worker brief allows; key as bearer header; no personal data |
| Evidence-backed delivery | PASS: merge needs identity, recomputed hash, locator read; scout entries are leads, not evidence |
| Honest claims | PASS: audio-only basis and production confound conceded; nothing counted before re-review |
| License / provenance | PASS: PDF stays in gitignored `docs/pdf/` with sha256 and source URL; short quotes only |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only (no native build) |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-106-c18-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  audit.md (Phase B: note-wording check)
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C18.json              reason C18-R1 only (links, argument_note)
docs/lab/paper/evidence/literature/search-log-C18.jsonl  one line per verification query, tagged RP-106
docs/lab/paper/evidence/literature/screening-C18.csv     one row per candidate decision
docs/pdf/                                cached PDF (already present; gitignored)
```
**Structure Decision**: reuse the umbrella pipeline; this feature edits only reason C18-R1 within `lit/C18.json` and
appends to the shared C18 log and screening file. Sibling features RP-107..RP-109 edit other reasons of the same
file, so edits are keyed JSON updates, one reason at a time, re-reading the file before each write.

## Complexity Tracking
None.
