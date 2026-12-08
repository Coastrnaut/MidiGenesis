# Implementation Plan: Evidence C11-R1 (RP-078)

**Branch**: `research/paper` (Spec Kit dir `rp-078-c11-r1-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-078-c11-r1-evidence/spec.md`

## Summary

Verify the three scout candidates for C11-R1 (HAL and Zhu et al. from scout-llm, proposed supporting; Cai et al. from
scout-contra, proposed contrary) against registry identity, the cached open-access PDF in `docs/pdf/` and the
locator; merge passing items into C11-R1 `links` or `contrary` with `revision: 3`, `merged_from`, `music_domain:
false` and, where the implementer's directness differs from the scout's, `directness_scout`; drop and log failures;
then revise the C11-R1 `argument_note` (at most 4 sentences) so it follows from counted and newly merged items and
concedes that one fixed format is itself a treatment and that a client-side contract cannot fix what the remote side
serves. Research only; no product code, no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits and sha256; Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST (plain User-Agent `MidiGenesis-research/0.1`), OpenAlex (bearer header built
from `openalex_key` at call time, never printed), cached PDFs in `docs/pdf/` (all three present; recomputed hash
prefixes f224b5ef, 6bee0717, 0397bc30 match the records); text extraction of the cached PDF to read each locator
**Storage**: `docs/lab/paper/evidence/literature/C11.json`, `lit/search-log-C11.jsonl`, `lit/screening-C11.csv` (only files written)
**Testing**: JSON parses; merged items carry all candidate fields plus the added fields; recomputed sha256 equals
recorded; note sentence count <= 4 and every named work is a C11-R1 counted link or merged item; `ctest --preset
windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (3 candidates; <= 9 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes wait for
the lead's "proceed"; re-read `lit/C11.json` (review-fix pass 560379dd and sibling RP-079..RP-081 edits) before every
write; no arXiv fetch expected (PDFs cached), otherwise >= 3 s between fetches and 60 s on HTTP 429
**Scale/Scope**: 1 reason, 3 candidates, 3 counted links unchanged

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to Crossref/OpenAlex as the worker brief allows; key only as a header |
| Evidence-backed delivery | PASS: merge only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: merged items unreviewed until the lead's re-review; contrary items never raise counts |
| License / provenance | PASS: PDFs stay in gitignored `docs/pdf/` with sha256; quotes < 15 words |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature (no C++/CMake) |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-078-c11-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C11.json              C11-R1.links (+HAL, +Zhu), C11-R1.contrary (+Cai), C11-R1.argument_note
docs/lab/paper/evidence/literature/search-log-C11.jsonl  verification queries tagged RP-078
docs/lab/paper/evidence/literature/screening-C11.csv     3 candidate decisions
docs/pdf/arxiv-2510.11977.pdf, arxiv-2507.02825.pdf, arxiv-2504.04715.pdf   read only (hash check, locator)
```

**Structure Decision**: Reuse the umbrella data model and contract (`specs/rp-001-evidence-round2`); add a merge
record contract for the scout merge step, shared in form with sibling features RP-079..RP-081.

## Complexity Tracking

None.
