# Implementation Plan: Evidence C13-R1 (metrics capture selected constructs)

**Branch**: none (research ledger task RP-086; Spec Kit dir `rp-086-c13-r1-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-086-c13-r1-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the 3 C13-R1 scout entries (Huang et al. 2025 MusicPrefs, Yin et al. 2023, Urbano, Schedl and Serra 2013),
merge each verified work into `links` of C13-R1 (partly contrary findings stated in `counterevidence`), add
`music_domain`, update the argument note so it concedes metric-preference agreement in narrow settings, and log every
check. The reason already has 3 counted links (2 direct); the work adds music-domain measurement (Huang) and symbolic
generation methodology (Yin). No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) one-liners for hashing and keyed JSON edits; Markdown/JSON/CSV
**Primary Dependencies**: OpenAlex (bearer key from file, never printed), Crossref (plain User-Agent), cached PDFs in
`docs/pdf/` (gitignored); `pdftotext` if present, else Python reading of the PDF text layer
**Storage**: `docs/lab/paper/evidence/literature/C13.json` (reason C13-R1 only), `lit/search-log-C13.jsonl`, `lit/screening-C13.csv`
**Testing**: quickstart checks (counts, hashes, sentence count, write scope) and
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` (no product change)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes; lead commits)
**Project Type**: research documentation (evidence feature)
**Performance Goals**: at most ~8 OpenAlex/Crossref calls for this reason; no download expected
**Constraints**: open access only; quotes < 15 words; no provider spend; no edits outside the 3 lit files and this
directory; another agent edits `lit/C13.json` until the lead says "proceed"
**Scale/Scope**: 1 reason, 3 scout entries (3 works), 1 argument note

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: outbound only to scholarly registries the worker brief allows; key as bearer header; no personal data |
| Evidence-backed delivery | PASS: each merge needs identity, cached hash, locator read; scout entries are leads, not evidence |
| Honest claims | PASS: partly contrary findings kept in `counterevidence`; directness per umbrella and round-2 precedent; nothing counted before re-review |
| License / provenance | PASS: PDFs stay in gitignored `docs/pdf/` with sha256 and source URL; short quotes only |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only (no native build) |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-086-c13-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C13.json              reason C13-R1 only (links, argument_note)
docs/lab/paper/evidence/literature/search-log-C13.jsonl  one line per verification query, tagged RP-086
docs/lab/paper/evidence/literature/screening-C13.csv     one row per candidate decision
docs/pdf/                                cached PDFs (already present; gitignored)
```
**Structure Decision**: reuse the umbrella pipeline; this feature edits only reason C13-R1 within `lit/C13.json` and
appends to the shared C13 log and screening file. Sibling features RP-087..RP-089 edit other reasons of the same file,
so edits are keyed JSON updates, one reason at a time, reloading the file before each write.

## Complexity Tracking
None.
