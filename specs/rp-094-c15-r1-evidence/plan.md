# Implementation Plan: Evidence C15-R1 (RP-094)

**Branch**: `research/paper` (Spec Kit dir `rp-094-c15-r1-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-094-c15-r1-evidence/spec.md`

## Summary

Verify the three scout-theory candidates for C15-R1 (MPB Corpus and Classical NCT as supporting links, Reed's
sub-circle idiom as contrary) against registry identity, the cached open-access PDF and its locator; merge each that
passes with `revision: 3`, `merged_from: "scout-theory"` and `music_domain: true`, else drop and log; confirm the
reviewer's Genchel wording is in place; then rewrite C15-R1's `argument_note` (at most 4 sentences) so its
entailment rests on the counted links and it concedes the strongest counterevidence. Research only; no product code,
no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits and sha256; Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST (plain User-Agent) for the three DOIs (TISMIR, J-STAGE/IPSJ, MTO); OpenAlex
(bearer header built from `openalex_key` at call time, never printed) for OpenAlex IDs; cached PDFs in `docs/pdf/`
(gitignored); text extraction of the cached PDF to read each locator
**Storage**: `docs/lab/paper/evidence/literature/C15.json`, `lit/search-log-C15.jsonl`, `lit/screening-C15.csv` (only files written)
**Testing**: JSON parses; merged items carry all candidate fields plus `revision`, `merged_from`, `music_domain`;
note sentence count <= 4; recomputed sha256 equals recorded (pre-checked 2026-12-03: 3 of 3 match);
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (3 candidates; <= 9 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes wait
for the lead's "proceed" and re-read `lit/C15.json` first (review-fix pass 560379dd; another agent edits it);
RP-095..RP-097 write the same three files, so edits are serialized and each touches only its own reason
**Scale/Scope**: 1 reason, 3 candidates, 3 counted links unchanged (2 direct)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to Crossref/OpenAlex as the worker brief allows; key only as a header |
| Evidence-backed delivery | PASS: candidates merged only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: merged items do not raise counted totals; they await independent re-review |
| License / provenance | PASS: PDFs stay in gitignored `docs/pdf/` with sha256; quotes < 15 words; no copied music |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature (no C++/CMake) |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-094-c15-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md  checklists/evidence.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C15.json              C15-R1.links (+MPB, +Classical NCT), C15-R1.contrary (+Reed), argument_note
docs/lab/paper/evidence/literature/search-log-C15.jsonl  verification queries tagged RP-094
docs/lab/paper/evidence/literature/screening-C15.csv     3 candidate decisions (claim_reason C15-R1)
docs/pdf/tismir2026-mpb-corpus.pdf, jip2026-classical-nct.pdf, reed2022-mto-subcircle.pdf   read only
```

**Structure Decision**: Reuse the umbrella data model and contract (`specs/rp-001-evidence-round2`); add a
per-candidate merge record contract for the scout merge step. Any audit trace table stays in this feature directory.

## Complexity Tracking

None.
