# Implementation Plan: Evidence C13-R3 (strong optimization can exploit proxies)

**Branch**: none (research ledger task RP-088; Spec Kit dir `rp-088-c13-r3-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-088-c13-r3-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Verify the 5 C13-R3 scout entries and place each by bearing: Wu et al. 2026 (symbolic music reward hacking, proposed
direct), the PESQetarian (speech metric gamed) and Beirami et al. 2025 (best-of-n KL bound, supports the finite-pool
qualifier) into `links`; Huang et al. 2025 (best-of-N hacking beyond a pool-size threshold) and NotaGen (moderate DPO
pressure raised proxy and preference together) into `contrary`. Update the argument note to concede NotaGen as the
strongest in-domain contrary and state that pool size and pressure matter. No product code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) one-liners for hashing and keyed JSON edits; Markdown/JSON/CSV
**Primary Dependencies**: OpenAlex (bearer key from file, never printed), Crossref (plain User-Agent), cached PDFs in
`docs/pdf/` (gitignored); `pdftotext` if present, else Python reading of the PDF text layer
**Storage**: `docs/lab/paper/evidence/literature/C13.json` (reason C13-R3 only), `lit/search-log-C13.jsonl`, `lit/screening-C13.csv`
**Testing**: quickstart checks and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes; lead commits)
**Project Type**: research documentation (evidence feature)
**Performance Goals**: at most ~12 OpenAlex/Crossref calls; no download expected
**Constraints**: open access only; quotes < 15 words; no provider spend; writes only in the 3 lit files and this
directory; wait for "proceed"
**Scale/Scope**: 1 reason, 5 scout entries (5 works), 1 argument note

All Technical Context items are known; no NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: scholarly registries only; key as bearer header; no personal data |
| Evidence-backed delivery | PASS: identity, cached hash and locator read before merge |
| Honest claims | PASS: two contrary works added and conceded; finite-pool qualifier kept |
| License / provenance | PASS: PDFs in gitignored `docs/pdf/` with sha256; short quotes only |
| Research does not implement | PASS: no src/, CMake, presets, tests or MG IDs |
| Native build gates | N/A: doc/research-only |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-088-c13-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md
```
### Research artifacts touched in Phase B
```text
docs/lab/paper/evidence/literature/C13.json              reason C13-R3 only (links, contrary, argument_note)
docs/lab/paper/evidence/literature/search-log-C13.jsonl  verification queries, tagged RP-088
docs/lab/paper/evidence/literature/screening-C13.csv     one row per candidate decision
```
**Structure Decision**: keyed edits to reason C13-R3 only; reload `lit/C13.json` before each write.

## Complexity Tracking
None.
