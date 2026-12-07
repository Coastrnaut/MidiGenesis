# Implementation Plan: Evidence C05-R2 (bounded edit actions)

**Branch**: `research/paper` (Spec Kit dir `rp-055-c05-r2-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-055-c05-r2-evidence/spec.md`

## Summary

Screen the 2 scout-llm candidates for C05-R2: verify and merge Diff-XYZ (arXiv 2510.12487) as an indirect link limited
to mechanical applicability and format dependence; skip the Cheng et al. preprint as a duplicate of the published
contrary already present (adding its arXiv id). Run and log at least 6 no-direct queries over OpenAlex and Crossref
and record `no_direct_search`. Rewrite the C05-R2 `argument_note`, keeping the anchoring concession. Target 3 links.

## Technical Context

**Language/Version**: Python 3 (stdlib, `-I`) helpers in the scratch folder; JSON/JSONL/CSV artifacts

**Primary Dependencies**: `pdftotext`; OpenAlex (bearer key header only) and Crossref for identity and no-direct
searches

**Storage**: `docs/lab/paper/evidence/literature/C05.json` (reasons[1]), `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`;
reading copies in `docs/pdf/`

**Testing**: JSON parse; sha256 recomputation; note sentence count; query count in `no_direct_search`; umbrella
contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`

**Target Platform**: shared checkout `C:/GIT/MidiGenesis`, no git writes by the worker

**Project Type**: research documentation package

**Performance Goals**: no-direct trail of 6-10 queries; shared C05 budget of at most 60 OpenAlex calls

**Constraints**: open access only, quotes under 15 words; implement waits for "proceed"

**OpenAlex unavailability** (checklist review 2026-12-03): the key is sent only as a bearer header; on HTTP 429 no
keyless or anonymous OpenAlex call is made; identity falls back to Crossref, DataCite, arXiv or Europe PMC and the
429 is logged in `lit/search-log-C05.jsonl` (spec Clarifications).

**Scale/Scope**: 1 reason, 2 candidates, 1 note, 1 search trail

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; only scholarly registries contacted; key only in a header |
| V Evidence-backed delivery | PASS (adapted): merges verified and logged; searches logged per query |
| VI Honest claims | PASS: Diff-XYZ not cited for task resolution; shortfall recorded if it fails; no padding |
| VII License/provenance | PASS: cached PDFs outside git with sha256 |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-055-c05-r2-evidence/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/c05-r2-merge.md
├── checklists/
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C05.json             reasons[1] (C05-R2): links, contrary (arxiv id on Cheng et al.), argument_note, no_direct_search
docs/lab/paper/evidence/literature/search-log-C05.jsonl identity lookups and >= 6 no-direct queries
docs/lab/paper/evidence/literature/screening-C05.csv    2 candidate rows + any lead-candidate rows from the search
```

**Structure Decision**: umbrella schema and contract unchanged; merge fields per the brief.

## Complexity Tracking

None.
