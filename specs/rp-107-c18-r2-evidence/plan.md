# Implementation Plan: Evidence C18-R2 (transformed motif recurrence across pieces)

**Branch**: none (research ledger task RP-107; Spec Kit dir `rp-107-c18-r2-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-107-c18-r2-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the two C18-R2 scout entries (Savage and Atkinson 2015, ISMIR, automatic tune-family identification; Baker and
Müllensiefen 2017, Frontiers in Psychology, listener recognition of Wagner leitmotives), merge each into `links` of
C18-R2 if identity, hash and locator check out, make a minimal note edit naming them, and log every check. The reason
already has 3 counted links and 1 direct; the work adds a second direct symbolic study and a listener-side study. No
product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) one-liners for hashing and keyed JSON edits; Markdown/JSON/CSV
**Primary Dependencies**: Crossref (plain User-Agent) for the Frontiers DOI; OpenAlex (bearer key from file, never
printed) and DOI resolution for the Zenodo DOI; cached PDFs in `docs/pdf/` (gitignored); `pdftotext` for locators
**Storage**: `docs/lab/paper/evidence/literature/C18.json` (reason C18-R2 only), `lit/search-log-C18.jsonl`, `lit/screening-C18.csv`
**Testing**: quickstart checks and `ctest --preset windows-msvc-release -R "^(governance|docs)\."` (no product change)
**Target Platform**: written in the shared checkout `C:/GIT/MidiGenesis`; since the owner rule of 2026-12-03 research files live in the research worktree `.claude/worktrees/research-paper` (branch research/paper); no git writes, the lead commits
**Project Type**: research documentation (evidence feature)
**Performance Goals**: at most ~5 registry calls for this reason; no arXiv fetch expected
**Constraints**: open access only; quotes < 15 words; no provider spend; no edits outside the 3 lit files; another
agent edits `lit/C18.json` until the lead says "proceed"
**Scale/Scope**: 1 reason, 2 scout entries (2 works), 1 argument note

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: outbound only to scholarly registries the worker brief allows; key as bearer header; no personal data |
| Evidence-backed delivery | PASS: each merge needs identity, recomputed hash, locator read; scout entries are leads, not evidence |
| Honest claims | PASS: in-sample tuning and within-work scope stated; nothing counted before re-review |
| License / provenance | PASS: PDFs stay in gitignored `docs/pdf/` with sha256 and source URL; short quotes only |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only (no native build) |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-107-c18-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C18.json              reason C18-R2 only (links, argument_note)
docs/lab/paper/evidence/literature/search-log-C18.jsonl  one line per verification query, tagged RP-107
docs/lab/paper/evidence/literature/screening-C18.csv     one row per candidate decision
docs/pdf/                                cached PDFs (already present; gitignored)
```
**Structure Decision**: reuse the umbrella pipeline; edit only reason C18-R2 in `lit/C18.json` with keyed JSON
updates, re-reading the file before each write (siblings RP-106, RP-108, RP-109 edit other reasons).

## Complexity Tracking
None.
