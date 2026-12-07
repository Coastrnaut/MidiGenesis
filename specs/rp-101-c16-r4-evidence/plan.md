# Implementation Plan: Evidence C16-R4 (RP-101)

**Branch**: `research/paper` (Spec Kit dir `rp-101-c16-r4-evidence`; no git branch, shared checkout) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-101-c16-r4-evidence/spec.md`

## Summary

Verify three scout-theory candidates for C16-R4 against Crossref/OpenAlex identity, the cached open-access PDFs and
their locators: Nelias et al. 2022 (tempo-dependent swing ratio and downbeat delay; proposed direct, narrowed to
within-style), Srinivasamurthy et al. 2017 (Hindustani tempo classes; proposed indirect) and Polak et al. 2016/2017
(Malian rhythm histograms; proposed indirect). Merge passing works into C16-R4 `links` with `revision: 3`,
`merged_from: "scout-theory"`, `music_domain: true`; drop and log failures. Update the `argument_note` (<= 4
sentences) so it keeps the ballroom pair as one line of evidence and the 79% caveat, adds the new lines as pending,
and answers the overlap/outlier and non-monotone-optimum counterevidence. Research only; no product code, no build.

## Technical Context

**Language/Version**: Python 3 stdlib (`python -I`) for JSON edits and sha256; Markdown/JSON/CSV artifacts
**Primary Dependencies**: Crossref REST (plain User-Agent), OpenAlex (bearer header, never printed); cached PDFs
`docs/pdf/nelias2022-commphys-swing.pdf`, `docs/pdf/srinivasamurthy2017-fdigh-hindustani.pdf`,
`docs/pdf/polak2016-pbr-malian.pdf`; `pdftotext`
**Storage**: `docs/lab/paper/evidence/literature/C16.json`, `lit/search-log-C16.jsonl`, `lit/screening-C16.csv`; audit trace here
**Testing**: JSON parses; merged items carry all fields; note <= 4 sentences naming only counted or merged works;
recomputed hashes equal recorded; `ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected
**Target Platform**: shared checkout `C:/GIT/MidiGenesis` (Windows)
**Project Type**: research documentation (evidence record)
**Performance Goals**: n/a (3 candidates; <= 6 registry calls)
**Constraints**: open access only; quotes < 15 words; no git writes; `.specify/feature.json` untouched; writes wait for
"proceed"; no fetches expected (all PDFs cached)
**Scale/Scope**: 1 reason, 3 candidates, 3 counted links unchanged

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| Offline core / privacy | PASS: no product change; outbound only to Crossref/OpenAlex; key only as a header |
| Evidence-backed delivery | PASS: merges only after identity, hash and locator checks; failures logged |
| Honest claims | PASS: within-style vs between-genre limit stated; non-Western audio corpora not presented as MIDI tests |
| License / provenance | PASS: PDFs in gitignored `docs/pdf/` with sha256; quotes < 15 words; no copied music |
| No co-author attribution / no git writes | PASS: lead commits |
| Native build gates | N/A: research/doc-only feature |

Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/rp-101-c16-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md            (speckit-tasks)
```

### Research artifacts touched (Phase B only)

```text
docs/lab/paper/evidence/literature/C16.json              C16-R4.links (+Nelias, +Srinivasamurthy, +Polak), argument_note
docs/lab/paper/evidence/literature/search-log-C16.jsonl  verification queries (tag RP-101)
docs/lab/paper/evidence/literature/screening-C16.csv     one decision row per candidate
docs/pdf/*.pdf                           read only (hash check, locator)
```

**Structure Decision**: Reuse the umbrella data model and contract (`specs/rp-001-evidence-round2`); add a merge record
contract; keep the audit trace in `research.md`.

## Complexity Tracking

None.
