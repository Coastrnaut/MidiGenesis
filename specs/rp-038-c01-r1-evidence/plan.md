# Implementation Plan: Evidence C01-R1 (RP-038)

**Branch**: `research/paper` (Spec Kit dir `rp-038-c01-r1-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-038-c01-r1-evidence/spec.md`

## Summary

Verify the single scout candidate for C01-R1 (NotaGen, scout-contra, proposed contrary) against registry identity,
the cached open-access PDF and its locator; merge it into C01-R1's `contrary` list with `revision: 3` and
`merged_from: "scout-contra"` if it passes, else drop and log; then rewrite C01-R1's `argument_note` (at most 4
sentences) so it follows from counted links and merged contrary items and concedes the strongest counterevidence.
Research only; no product code, no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits and sha256; Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST (plain User-Agent), OpenAlex (bearer header from `openalex_key`, never printed),
cached PDFs in `docs/pdf/` (gitignored); text extraction of the cached PDF to read the locator
**Storage**: `docs/lab/paper/evidence/literature/C01.json`, `lit/search-log-C01.jsonl`, `lit/screening-C01.csv` (only files written)
**Testing**: JSON parses; schema fields present on the merged item; sentence count of the note <= 4; hash recomputed
equals recorded; `ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected (no specs/MG governance
files touched beyond this directory)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (1 candidate; <= 5 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes wait
for the lead's "proceed" (another agent edits `lit/C01.json`); arXiv >= 3 s between fetches (none expected: PDF cached)
**Scale/Scope**: 1 reason, 1 candidate, 3 counted links unchanged

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to Crossref/OpenAlex as the worker brief allows; key sent only as a header |
| Evidence-backed delivery | PASS: candidate merged only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: contrary item does not raise counts; merged items await independent re-review |
| License / provenance | PASS: PDF stays in gitignored `docs/pdf/` with sha256; quotes < 15 words |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature (no C++/CMake) |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-038-c01-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C01.json              C01-R1.contrary (+NotaGen), C01-R1.argument_note
docs/lab/paper/evidence/literature/search-log-C01.jsonl  verification queries
docs/lab/paper/evidence/literature/screening-C01.csv     candidate decision
docs/pdf/arxiv-2502.18008.pdf            read only (hash check)
```

**Structure Decision**: Reuse the umbrella data model and contract (`specs/rp-001-evidence-round2`); add a per-candidate
merge record contract for the scout merge step.

## Complexity Tracking

None.
