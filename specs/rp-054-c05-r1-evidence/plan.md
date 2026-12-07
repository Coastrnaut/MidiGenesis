# Implementation Plan: Evidence C05-R1 (tool observations ground reasoning)

**Branch**: `research/paper` (Spec Kit dir `rp-054-c05-r1-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-054-c05-r1-evidence/spec.md`

## Summary

Screen the 3 scout candidates for C05-R1 (CSyMR, Ferdowsi et al., ToolBeHonest), verify each one the worker merges
(identity, cached PDF sha256, locator read in the full text), merge CSyMR into `links` and ToolBeHonest into `contrary`
with `revision: 3` and `merged_from`, exclude Ferdowsi for this reason, rewrite the C05-R1 `argument_note` and log a
`wording_log` proposal for the clause "not yet for note inspection". No product code; reuses the umbrella pipeline of
`specs/rp-001-evidence-round2`.

## Technical Context

**Language/Version**: Python 3 (stdlib, run with `-I`) for small inspection and edit helpers in the scratch folder;
JSON/JSONL/CSV artifacts

**Primary Dependencies**: `pdftotext` (Git for Windows mingw64) for locator reading; OpenAlex (bearer key from
`openalex_key`, never printed) and Crossref for identity; arXiv PDFs only if a cached copy is missing

**Storage**: `docs/lab/paper/evidence/literature/C05.json`, `lit/search-log-C05.jsonl`, `lit/screening-C05.csv`; reading copies in
`docs/pdf/` (gitignored); scratch `.../scratchpad/sk-c05/`

**Testing**: JSON parse check of `C05.json`; sha256 recomputation against candidate records; note sentence count; the
umbrella contract `specs/rp-001-evidence-round2/contracts/reason-evidence.md`; `ctest --preset windows-msvc-release -R
"^(governance|docs)\."` is run by the lead (research-only rule)

**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows), no git writes by the worker

**Project Type**: research documentation package

**Performance Goals**: at most 60 OpenAlex calls per worker across C05; arXiv at least 3 s apart, 60 s wait on HTTP 429

**Constraints**: open access only, quotes under 15 words, no personal data, no provider spend; implement waits for the
lead's "proceed" (another agent edits `lit/C05.json` first)

**OpenAlex unavailability** (checklist review 2026-12-03): the key is sent only as a bearer header; on HTTP 429 no
keyless or anonymous OpenAlex call is made; identity falls back to Crossref, DataCite, arXiv or Europe PMC and the
429 is logged in `lit/search-log-C05.jsonl` (spec Clarifications).

**Scale/Scope**: 1 reason, 3 candidates, 1 argument note

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to OpenAlex, Crossref and arXiv as the brief allows; key sent only as a header |
| V Evidence-backed delivery | PASS (adapted): each merge carries identity, locator and sha256; drops are logged; merged links stay unreviewed |
| VI Honest claims | PASS: directness per umbrella definition; reason wording not strengthened before re-review |
| VII License/provenance | PASS: cached PDFs stay outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-054-c05-r1-evidence/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/c05-r1-merge.md
├── checklists/
└── tasks.md
```

### Research artifacts touched (repository)

```text
docs/lab/paper/evidence/literature/C05.json             reasons[0] (C05-R1): links, contrary, argument_note; wording_log entry
docs/lab/paper/evidence/literature/search-log-C05.jsonl identity and verification lookups
docs/lab/paper/evidence/literature/screening-C05.csv    one decision per candidate
docs/pdf/                               reading copies (read only unless a copy is missing)
```

**Structure Decision**: Reuse the umbrella record schema and contract unchanged; this feature adds only the merge
fields `revision` and `merged_from` defined by the brief.

## Complexity Tracking

None.
