# Implementation Plan: Evidence C16-R1 (RP-098)

**Branch**: `research/paper` (Spec Kit dir `rp-098-c16-r1-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-098-c16-r1-evidence/spec.md`

## Summary

Verify the single scout candidate for C16-R1 (BEAT, arxiv:2604.19532, scout-music, proposed supports, direct) against
registry identity (OpenAlex and the PMLR/arXiv records), the cached open-access PDF and its locator; merge it into
C16-R1 `links` with `revision: 3`, `merged_from: "scout-music"` and `music_domain: true` if it passes, else drop and
log; then check C16-R1's `argument_note` (at most 4 sentences) against the reviewer's FIGARO wording and extend it so it
follows from counted links and the merged item and concedes the over-regularisation counterevidence. Research only; no
product code, no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits and sha256; Markdown/JSON/CSV artifacts
**Primary Dependencies**: OpenAlex (bearer header from `openalex_key`, never printed), Crossref (plain User-Agent),
cached PDF `docs/pdf/pmlr2026-beat-tokenization.pdf` (gitignored); `pdftotext` extraction to read the locator
**Storage**: `docs/lab/paper/evidence/literature/C16.json`, `lit/search-log-C16.jsonl`, `lit/screening-C16.csv` (only lit files
written); audit trace in this feature directory
**Testing**: JSON parses; merged item has every candidate field plus `revision`, `merged_from`, `music_domain`;
note has <= 4 sentences and names only counted or merged works; recomputed sha256 equals recorded;
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (1 candidate; <= 4 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes wait
for the lead's "proceed" (another agent edits `lit/C16.json`); arXiv >= 3 s between fetches (none expected: PDF cached)
**Scale/Scope**: 1 reason, 1 candidate, 3 counted links unchanged

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to OpenAlex/Crossref as the worker brief allows; key sent only as a header |
| Evidence-backed delivery | PASS: candidate merged only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: merged link does not raise counts; awaits independent re-review; no quality claim from groove fidelity |
| License / provenance | PASS: PDF stays in gitignored `docs/pdf/` with sha256; quotes < 15 words; no copied music |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature (no C++/CMake) |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-098-c16-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C16.json              C16-R1.links (+BEAT), C16-R1.argument_note
docs/lab/paper/evidence/literature/search-log-C16.jsonl  verification queries (tag RP-098)
docs/lab/paper/evidence/literature/screening-C16.csv     candidate decision
docs/pdf/pmlr2026-beat-tokenization.pdf  read only (hash check, locator)
```

**Structure Decision**: Reuse the umbrella data model and contract (`specs/rp-001-evidence-round2`); add a per-candidate
merge record contract and keep the audit trace table in `research.md` of this directory.

## Complexity Tracking

None.
