# Implementation Plan: Evidence C05-R4 (traces permit error attribution)

**Branch**: `research/paper` (Spec Kit dir `rp-057-c05-r4-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-057-c05-r4-evidence/spec.md`

## Summary

Screen the 4 scout-hci candidates for C05-R4: merge Cococo (direct, music; analogy to stored traces stated) and AI
Chains (relabelled indirect; different method) into `links`; merge AGDebugger's "inspection stays laborious" finding
into `contrary`; exclude HaLLMark. Verify every merge. Rewrite the `argument_note`, keeping the step-attribution
concession (Who&When) and adding AGDebugger. No `no_direct_search` is needed if Cococo verifies; otherwise run it.

## Technical Context

**Language/Version**: Python 3 (stdlib, `-I`) helpers in scratch; JSON/JSONL/CSV artifacts

**Primary Dependencies**: `pdftotext`; OpenAlex (bearer key header) and Crossref for identity (Cococo has no arXiv id:
identity via Crossref DOI 10.1145/3313831.3376739; cached file is an author copy)

**Storage**: `docs/lab/paper/evidence/literature/C05.json` (reasons[3]), `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`;
reading copies in `docs/pdf/`

**Testing**: JSON parse; sha256 recomputation; note sentence count; link count <= 5; umbrella contract

**Target Platform**: shared checkout, no git writes by the worker

**Project Type**: research documentation package

**Performance Goals**: identity lookups only (4); no-direct trail only if Cococo fails

**Constraints**: open access only (author copy must be a lawful author-posted copy; source URL recorded); quotes under
15 words; implement waits for "proceed"

**OpenAlex unavailability** (checklist review 2026-12-03): the key is sent only as a bearer header; on HTTP 429 no
keyless or anonymous OpenAlex call is made; identity falls back to Crossref, DataCite, arXiv or Europe PMC and the
429 is logged in `lit/search-log-C05.jsonl` (spec Clarifications).

**Scale/Scope**: 1 reason, 4 candidates, 1 note

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; only scholarly registries contacted |
| V Evidence-backed delivery | PASS (adapted): verified merges, logged drops and label corrections |
| VI Honest claims | PASS: Cococo's qualitative, step-by-step nature stated; AI Chains relabelled indirect |
| VII License/provenance | PASS: author copy checked for lawful source; sha256 recorded |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-057-c05-r4-evidence/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/c05-r4-merge.md
├── checklists/
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C05.json             reasons[3] (C05-R4): links, contrary, argument_note
docs/lab/paper/evidence/literature/search-log-C05.jsonl identity lookups
docs/lab/paper/evidence/literature/screening-C05.csv    4 candidate rows
```

**Structure Decision**: umbrella schema and contract unchanged; merge fields per the brief.

## Complexity Tracking

None.
