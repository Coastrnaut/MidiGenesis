# Implementation Plan: Evidence C16-R2 (RP-099)

**Branch**: `research/paper` (Spec Kit dir `rp-099-c16-r2-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-099-c16-r2-evidence/spec.md`

## Summary

Verify the single scout candidate for C16-R2 (Makris, Guo, Kaliakatsos-Papakostas and Herremans 2022, conditional
drums with compound words, doi:10.1007/978-3-031-03789-4_12 / arXiv 2202.04464, scout-music, proposed supports,
direct) against Crossref/OpenAlex identity, the cached arXiv PDF and its locator. Decide the verdict by whether a
reported measure relates the generated drums to the conditioning tracks (supports) or not (partial). Merge into
C16-R2 `links` with `revision: 3`, `merged_from: "scout-music"`, `music_domain: true`; else drop and log. If no direct
supporting link results, run at least 6 queries across 2 or more sources and add a one-line `no_direct_search`.
Update the `argument_note` (<= 4 sentences) so it follows from counted, partial-labelled and merged links and concedes
MuseGAN overshoot, metre-only adequacy and single-reference alignment. Record a proposed rewording of the narrowed
reason for the lead. Research only; no product code, no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits and sha256; Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST (plain User-Agent), OpenAlex (bearer header from `openalex_key`, never
printed), cached PDF `docs/pdf/arxiv-2202.04464.pdf` (gitignored; `docs/pdf/ax-2202.04464.pdf` also present, hash
compared); `pdftotext` extraction to read the locator
**Storage**: `docs/lab/paper/evidence/literature/C16.json`, `lit/search-log-C16.jsonl`, `lit/screening-C16.csv` (only lit files
written); audit trace and proposed rewording in this feature directory
**Testing**: JSON parses; merged item fields; note <= 4 sentences naming only counted, partial or merged works;
recomputed sha256 equals recorded; if closure written, >= 6 RP-099 queries across >= 2 sources;
`ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (1 candidate; <= 4 verification calls, up to ~8 search calls if a closure is needed;
OpenAlex <= 60 searches per worker)
**Constraints**: open access only (Springer chapter read via arXiv preprint); quotes < 15 words; no git writes;
`.specify/feature.json` untouched; writes wait for "proceed"; arXiv >= 3 s between fetches, 60 s on HTTP 429
**Scale/Scope**: 1 reason, 1 candidate, 2 counted + 2 partial links unchanged

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to OpenAlex/Crossref/arXiv PDF as the brief allows; key only as a header |
| Evidence-backed delivery | PASS: merge only after identity, hash and locator checks; closure backed by a logged query trail |
| Honest claims | PASS: merged link uncounted until re-review; reason text and claim clause unchanged before re-review |
| License / provenance | PASS: PDF in gitignored `docs/pdf/` with sha256; quotes < 15 words |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-099-c16-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C16.json              C16-R2.links (+Makris 2022), argument_note, optional no_direct_search
docs/lab/paper/evidence/literature/search-log-C16.jsonl  verification and closure queries (tag RP-099)
docs/lab/paper/evidence/literature/screening-C16.csv     candidate decision (+ closure screening rows if searched)
docs/pdf/arxiv-2202.04464.pdf            read only (hash check, locator)
```

**Structure Decision**: Reuse the umbrella data model and contract (`specs/rp-001-evidence-round2`); add a
per-candidate merge record contract; keep the audit trace and proposed rewording in `research.md`.

## Complexity Tracking

None.
