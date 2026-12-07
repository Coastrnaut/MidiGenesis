# Implementation Plan: Evidence C04-R4 (explicit scheduling exposes conflicts in concurrent work)

**Branch**: none (research ledger task RP-053; Spec Kit dir `rp-053-c04-r4-evidence`; lead commits on `main`) |
**Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-053-c04-r4-evidence/spec.md`; umbrella plan
`specs/rp-001-evidence-round2/plan.md` and contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

## Summary
Apply the round-2 review to C04-R4 (move Cassandra and TeamWATCH out of `links`; Cassandra contrary only; confirm the
NP-Bench sequential-dependency contrary), verify the 4 scout-llm candidates (STALE "Passes Alone, Fails Together",
RoCo, HMAS, CodeCRDT) and merge them by bearing, rewrite the argument note with the five reviewer fixes, and record a
music no-direct trail. Target: at least 2 counted or newly merged links that support the replaced wording. No product
code, no native build.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer key from file), Crossref, cached PDFs in `docs/pdf/`, `pdftotext`
**Storage**: `docs/lab/paper/evidence/literature/C04.json` (reason C04-R4 only), `lit/search-log-C04.jsonl`, `lit/screening-C04.csv`
**Testing**: quickstart checks; `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (no git writes)
**Project Type**: research documentation (evidence feature, P1, formerly blocked)
**Performance Goals**: about 4 identity calls; at least 4 new music queries (2 already logged)
**Constraints**: open access only; quotes < 15 words; no provider spend; write scope = 3 lit files; wait for "proceed"
**Scale/Scope**: 1 reason, 4 candidates, 2 link removals, 1 argument note, 1 music no-direct trail

No NEEDS CLARIFICATION remains (see research.md).

## Constitution Check
| Principle | Status |
|---|---|
| Offline default / privacy | PASS: registry calls only; key as bearer header |
| Evidence-backed delivery | PASS: identity, hash, locator checked; reviewer verdicts applied |
| Honest claims | PASS: single-preprint basis and sequential tie conceded; partial links removed, not padded |
| License / provenance | PASS: PDFs gitignored with sha256 |
| Research does not implement | PASS |
| Native build gates | N/A: research-only |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-053-c04-r4-evidence/  spec.md plan.md research.md data-model.md quickstart.md contracts/merge-record.md
                               checklists/ tasks.md
docs/lab/paper/evidence/literature/C04.json (C04-R4 links, removed_links, contrary, argument_note, no_direct_search)
docs/lab/paper/evidence/literature/search-log-C04.jsonl  docs/lab/paper/evidence/literature/screening-C04.csv
```
**Structure Decision**: umbrella pipeline; keyed edits to C04-R4 only.

## Complexity Tracking
None.
