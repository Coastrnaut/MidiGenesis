# Implementation Plan: Evidence C13-R2 (metric distributions need a matched reference)

**Branch**: none (research ledger task RP-087; Spec Kit dir `rp-087-c13-r2-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-087-c13-r2-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the 2 C13-R2 scout entries: merge Kumar and Sarmento 2023 (corpus-dependent real-data reference values) into
`links`; screen out Pop Music Transformer again (the revision-2 reviewer objection is not answered). Align the McKay
and Fujinaga worker directness with the round-2 review (indirect), update the argument note so it keeps the lead's
joint-feature narrowing and the encoding concession, and log every check. No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) one-liners for hashing and keyed JSON edits; Markdown/JSON/CSV
**Primary Dependencies**: OpenAlex (bearer key from file, never printed), Crossref (plain User-Agent), cached PDFs in
`docs/pdf/` (gitignored); `pdftotext` if present, else Python reading of the PDF text layer
**Storage**: `docs/lab/paper/evidence/literature/C13.json` (reason C13-R2 only), `lit/search-log-C13.jsonl`, `lit/screening-C13.csv`
**Testing**: quickstart checks and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes; lead commits)
**Project Type**: research documentation (evidence feature)
**Performance Goals**: at most ~6 OpenAlex/Crossref calls; no download expected
**Constraints**: open access only; quotes < 15 words; no provider spend; writes only in the 3 lit files and this
directory; wait for "proceed"
**Scale/Scope**: 1 reason, 2 scout entries, 1 directness fix, 1 argument note

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: scholarly registries only; key as bearer header; no personal data |
| Evidence-backed delivery | PASS: identity, cached hash and locator read before merge |
| Honest claims | PASS: reviewer removal respected; encoding gap kept conceded; review directness wins |
| License / provenance | PASS: PDFs in gitignored `docs/pdf/` with sha256; short quotes only |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-087-c13-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C13.json              reason C13-R2 only (links, McKay directness, argument_note)
docs/lab/paper/evidence/literature/search-log-C13.jsonl  verification queries, tagged RP-087
docs/lab/paper/evidence/literature/screening-C13.csv     one row per candidate decision
```
**Structure Decision**: keyed edits to reason C13-R2 only; reload `lit/C13.json` before each write (siblings
RP-086/088/089 edit other reasons).

## Complexity Tracking
None.
