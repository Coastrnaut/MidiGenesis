# Implementation Plan: Evidence C15-R4 (RP-097)

**Branch**: `research/paper` (Spec Kit dir `rp-097-c15-r4-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-097-c15-r4-evidence/spec.md`

## Summary

Verify the two scout-theory candidates for C15-R4 (Scientific Reports 2025 harmonicity and hearing out voices,
proposed direct; Ragert et al. 2014 PLoS ONE, proposed include_weak) against registry identity, the cached
open-access PDF, the locator and the "why" test on each work's own finding; merge what passes into C15-R4 `links` with
`revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`, else drop and log (Ragert's expected outcome is
a drop); then keep the argument note (at most 4 sentences) on the counted links with the collision-evidence
concession. Research only; no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`); Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST for doi:10.1038/s41598-025-16404-8 and doi:10.1371/journal.pone.0084085;
OpenAlex bearer header from `openalex_key` (never printed) for OpenAlex IDs; cached PDFs
`scirep2025-harmonicity-voices.pdf` and `ragert2014-plosone-streams.pdf` in `docs/pdf/` (pre-check 2026-12-03: both
sha256 match)
**Storage**: `docs/lab/paper/evidence/literature/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv` (only files written)
**Testing**: JSON parses; merged item fields present; note sentence count <= 4; hashes recomputed;
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (2 candidates; <= 6 registry calls)
**Constraints**: open access only (both CC-BY); quotes < 15 words; no git writes; `.specify/feature.json` untouched;
writes wait for "proceed" and re-read `lit/C15.json`; edits touch only C15-R4; no new collision search
**Scale/Scope**: 1 reason, 2 candidates, 3 counted links unchanged (1 direct)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to Crossref/OpenAlex; key only as a header |
| Evidence-backed delivery | PASS: merge only after identity, hash, locator and own-finding checks; failures logged |
| Honest claims | PASS: exploratory edge-voice effect stated as exploratory; collision absence still conceded |
| License / provenance | PASS: PDFs in gitignored `docs/pdf/` with sha256; quotes < 15 words |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-097-c15-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C15.json              C15-R4.links (+Sci Rep 2025; Ragert only if its own results bear), argument_note
docs/lab/paper/evidence/literature/search-log-C15.jsonl  verification queries tagged RP-097
docs/lab/paper/evidence/literature/screening-C15.csv     2 candidate decisions (claim_reason C15-R4)
docs/pdf/scirep2025-harmonicity-voices.pdf, ragert2014-plosone-streams.pdf   read only
```

**Structure Decision**: Reuse the umbrella data model and contract; per-candidate merge contract in
`contracts/merge-record.md` (adds the own-finding rule). Audit trace tables stay in this feature directory.

## Complexity Tracking

None.
