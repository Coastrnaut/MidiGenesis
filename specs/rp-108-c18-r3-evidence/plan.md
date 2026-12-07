# Implementation Plan: Evidence C18-R3 (track order regularities as checkable, user-chosen settings)

**Branch**: none (research ledger task RP-108; Spec Kit dir `rp-108-c18-r3-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-108-c18-r3-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the three C18-R3 scout entries (2 distinct works): Schweiger et al. 2025 (EPJ Data Science, order-sensitive
playlist coherence with a shuffle baseline) into `links`, and Vall et al. 2019 (IJMIR, order barely matters for
next-song prediction; offered by scout-theory and scout-contra) once into `contrary`; make a minimal note edit naming
both; log every check; report the Bittner directness mismatch. The reason already has 3 counted links and 1 direct.
No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) one-liners for hashing and keyed JSON edits; Markdown/JSON/CSV
**Primary Dependencies**: Crossref (plain User-Agent) for both DOIs; OpenAlex (bearer key, never printed) only as a
fallback; cached PDFs in `docs/pdf/` (gitignored); `pdftotext` for locators
**Storage**: `docs/lab/paper/evidence/literature/C18.json` (reason C18-R3 only), `lit/search-log-C18.jsonl`, `lit/screening-C18.csv`
**Testing**: quickstart checks and `ctest --preset windows-msvc-release -R "^(governance|docs)\."` (no product change)
**Target Platform**: written in the shared checkout `C:/GIT/MidiGenesis`; since the owner rule of 2026-12-03 research files live in the research worktree `.claude/worktrees/research-paper` (branch research/paper); no git writes, the lead commits
**Project Type**: research documentation (evidence feature)
**Performance Goals**: at most ~4 registry calls for this reason; no arXiv fetch expected
**Constraints**: open access only; quotes < 15 words; no provider spend; no edits outside the 3 lit files; another
agent edits `lit/C18.json` until the lead says "proceed"
**Scale/Scope**: 1 reason, 3 scout entries (2 works), 1 argument note

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: outbound only to scholarly registries the worker brief allows; no personal data |
| Evidence-backed delivery | PASS: each merge needs identity, recomputed hash, locator read; scout entries are leads, not evidence |
| Honest claims | PASS: the "order barely matters" result is recorded as contrary and conceded; nothing counted before re-review |
| License / provenance | PASS: PDFs stay in gitignored `docs/pdf/` with sha256 and source URL; short quotes only |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only (no native build) |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-108-c18-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C18.json              reason C18-R3 only (links, contrary, argument_note)
docs/lab/paper/evidence/literature/search-log-C18.jsonl  one line per verification query, tagged RP-108
docs/lab/paper/evidence/literature/screening-C18.csv     one row per distinct work
docs/pdf/                                cached PDFs (already present; gitignored)
```
**Structure Decision**: reuse the umbrella pipeline; edit only reason C18-R3 in `lit/C18.json` with keyed JSON
updates, re-reading the file before each write (siblings RP-106, RP-107, RP-109 edit other reasons).

## Complexity Tracking
None.
