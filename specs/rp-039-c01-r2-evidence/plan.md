# Implementation Plan: Evidence C01-R2 (RP-039)

**Branch**: `research/paper` (Spec Kit dir `rp-039-c01-r2-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-039-c01-r2-evidence/spec.md`

## Summary

Verify the scout candidate for C01-R2 (Grammar-Aligned Decoding, Park et al., NeurIPS 2024; scout-contra, proposed
contrary) against Crossref/OpenAlex identity, the cached arXiv PDF hash and its locator (Abstract, Sec 1, Sec 4 Figs
5-7); merge it into C01-R2's `contrary` list with `revision: 3`, `merged_from: "scout-contra"`, or drop and log. Rewrite
the `argument_note` (at most 4 sentences): ChatMusician, Synchromesh and PICARD entail the reason; strongest
counterevidence is ChatMusician's fine-tuned 99.6% parseable rate; cost-side items (Tam et al., Grammar-Aligned
Decoding) are conceded with a clause labelled as this system's design (validation after generation, cost moves to
retries). Research only; no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV
**Primary Dependencies**: Crossref (DOI 10.52202/079017-0774, NeurIPS proceedings), OpenAlex (bearer header, arXiv
2405.21047), cached `docs/pdf/arxiv-2405.21047.pdf`
**Storage**: `lit/C01.json`, `lit/search-log-C01.jsonl`, `lit/screening-C01.csv`
**Testing**: JSON parses; merged item fields; sha256 match; note <= 4 sentences; governance/docs ctest unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (1 candidate)
**Constraints**: as RP-038 (open access, quotes < 15 words, no git writes, wait for "proceed", feature.json untouched)
**Scale/Scope**: 1 reason, 1 candidate, 3 counted links unchanged

## Constitution Check

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: registry calls only; key as header only |
| Evidence-backed delivery | PASS: merge only after identity/hash/locator checks |
| Honest claims | PASS: system design statement labelled as such, not literature (FR-011) |
| License / provenance | PASS: PDF in gitignored `docs/pdf/`, sha256 recorded |
| Native build gates | N/A: research/doc-only |

Post-design re-check: PASS.

## Project Structure

```text
specs/rp-039-c01-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md
```

Research artifacts touched in Phase B: `docs/lab/paper/evidence/literature/C01.json` (C01-R2.contrary, C01-R2.argument_note),
`lit/search-log-C01.jsonl`, `lit/screening-C01.csv`; `docs/pdf/arxiv-2405.21047.pdf` read only.

**Structure Decision**: Same as RP-038; the merge contract is identical.

## Complexity Tracking

None.
