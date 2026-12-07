# Implementation Plan: Evidence C16-R3 (RP-100)

**Branch**: `research/paper` (Spec Kit dir `rp-100-c16-r3-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-100-c16-r3-evidence/spec.md`

## Summary

Verify three distinct candidate works for C16-R3 against Crossref/OpenAlex identity, the cached open-access PDFs and
their locators: Nelias et al. 2022 (proposed link, direct), Datseris et al. 2019 (proposed contrary) and Senn et al.
2016 (proposed contrary by scout-theory and scout-contra; merged once). Merge each passing work with `revision: 3`,
`merged_from` and `music_domain: true`; fill empty entailment/limitations from the text read; drop and log failures.
Rewrite the `argument_note` (<= 4 sentences) so it keeps "encodes variation" separate from "improves quality" and
concedes that quantized timing was rated as well or better. Research only; no product code, no native build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits and sha256; Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST (plain User-Agent), OpenAlex (bearer header, never printed); cached PDFs
`docs/pdf/nelias2022-commphys-swing.pdf`, `docs/pdf/datseris2019-scirep-swing.pdf`,
`docs/pdf/senn2016-fpsyg-microtiming.pdf` (= `docs/pdf/fpsyg-2016.01487.pdf`, identical sha256); `pdftotext`
**Storage**: `docs/lab/paper/evidence/literature/C16.json`, `lit/search-log-C16.jsonl`, `lit/screening-C16.csv`; audit trace here
**Testing**: JSON parses; merged items carry all fields; Senn appears once; note <= 4 sentences naming only counted or
merged works; recomputed hashes equal recorded; `ctest --preset windows-msvc-release -R "^(governance|docs)\."`
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (3 works; <= 6 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes wait for
"proceed"; no fetches expected (all PDFs cached)
**Scale/Scope**: 1 reason, 3 works (4 candidate records), 3 counted links unchanged

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to Crossref/OpenAlex; key only as a header |
| Evidence-backed delivery | PASS: merges only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: listening counterevidence merged and conceded; no groove/quality claim; merged items uncounted |
| License / provenance | PASS: PDFs in gitignored `docs/pdf/` with sha256; quotes < 15 words; no fabricated listening |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-100-c16-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C16.json              C16-R3.links (+Nelias), C16-R3.contrary (+Datseris, +Senn), argument_note
docs/lab/paper/evidence/literature/search-log-C16.jsonl  verification queries (tag RP-100)
docs/lab/paper/evidence/literature/screening-C16.csv     one decision row per work
docs/pdf/*.pdf                           read only (hash check, locator)
```

**Structure Decision**: Reuse the umbrella data model and contract (`specs/rp-001-evidence-round2`); add a merge record
contract with the duplicate-scout rule; keep the audit trace in `research.md`.

## Complexity Tracking

None.
