# Implementation Plan: Evidence C05-R3 (validation rejects invalid proposals)

**Branch**: `research/paper` (Spec Kit dir `rp-056-c05-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-056-c05-r3-evidence/spec.md`

## Summary

Screen the 4 C05-R3 candidates: merge Ferdowsi et al. (indirect, different method) into `links`; exclude Cococo for
this reason; merge EvalGen and tau-bench into `contrary`. Each merge is verified (identity, sha256, locator). Run at
least 6 no-direct queries and record `no_direct_search`. Rewrite the `argument_note` naming EvalGen as the strongest
contrary and conceding the tau-bench scope limit.

## Technical Context

**Language/Version**: Python 3 (stdlib, `-I`) helpers in scratch; JSON/JSONL/CSV artifacts

**Primary Dependencies**: `pdftotext`; OpenAlex (bearer key header) and Crossref

**Storage**: `docs/lab/paper/evidence/literature/C05.json` (reasons[2]), `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`;
reading copies in `docs/pdf/`

**Testing**: JSON parse; sha256 recomputation; note sentence count; no-direct query count; umbrella contract

**Target Platform**: shared checkout, no git writes by the worker

**Project Type**: research documentation package

**Performance Goals**: 6-10 no-direct queries; shared C05 OpenAlex budget of at most 60 calls

**Constraints**: open access only; quotes under 15 words; implement waits for "proceed"

**OpenAlex unavailability** (checklist review 2026-12-03): the key is sent only as a bearer header; on HTTP 429 no
keyless or anonymous OpenAlex call is made; identity falls back to Crossref, DataCite, arXiv or Europe PMC and the
429 is logged in `lit/search-log-C05.jsonl` (spec Clarifications).

**Scale/Scope**: 1 reason, 4 candidates (2 links, 2 contrary), 1 note, 1 search trail

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; only scholarly registries contacted |
| V Evidence-backed delivery | PASS (adapted): verified merges, logged drops, merged links unreviewed |
| VI Honest claims | PASS: human validation labelled as such; tau-bench conceded; no direct link claimed without music evidence |
| VII License/provenance | PASS: cached PDFs outside git with sha256 |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-056-c05-r3-evidence/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/c05-r3-merge.md
├── checklists/
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C05.json             reasons[2] (C05-R3): links, contrary, argument_note, no_direct_search
docs/lab/paper/evidence/literature/search-log-C05.jsonl identity lookups and >= 6 no-direct queries
docs/lab/paper/evidence/literature/screening-C05.csv    4 candidate rows (+ lead-candidate rows)
```

**Structure Decision**: umbrella schema and contract unchanged; merge fields per the brief.

## Complexity Tracking

None.
