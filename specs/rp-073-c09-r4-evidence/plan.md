# Implementation Plan: Evidence C09-R4 (RP-073)

**Branch**: `research/paper` (Spec Kit dir `rp-073-c09-r4-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-073-c09-r4-evidence/spec.md`

## Summary
Verify the three scout-repro candidates for C09-R4 and merge them: Hentschel et al. 2025 into `links` (direct,
provisional), Boutard and Guastavino 2012 into `contrary`, Polfreman et al. 2006 into `links` (indirect) or `contrary`
depending on what its locator shows. Rewrite the `argument_note` from RO-Crate, CDE and merged links (ReproZip not cited
for support), conceding obsolescence and capture-completeness. Run and log >= 6 no-direct queries; write
`no_direct_search` only if Hentschel et al. fails verification.

## Technical Context
**Language/Version**: Python 3 stdlib (`python -I`) for hashing and JSON edits
**Primary Dependencies**: Crossref (DOIs of all three), OpenAlex (bearer header from key file), cached PDFs in
`docs/pdf/` (`repro-annotated-corpus-scidata2025.pdf`, `repro-timetorewire-os2006.pdf`,
`repro-gesturefollowing-cmj2012.pdf`); `pdftotext` or equivalent
**Storage**: `docs/lab/paper/evidence/literature/C09.json`, `lit/search-log-C09.jsonl`, `lit/screening-C09.csv`
**Testing**: [contracts/merge-record.md](contracts/merge-record.md); [quickstart.md](quickstart.md)
**Target Platform**: shared checkout `C:/GIT/MidiGenesis`
**Project Type**: research documentation feature (no native build)
**Performance Goals**: n/a; OpenAlex calls within the C09 package budget (<= 60)
**Constraints**: open access only (Sci Data is OA; the other two are repository copies); quotes < 15 words; no git
writes; no `.specify/feature.json`; Phase B after "proceed"; serial writer after RP-072
**Scale/Scope**: 1 reason, 3 candidates, >= 6 no-direct queries

## Constitution Check
| Principle | Status |
|---|---|
| V Evidence-backed delivery | PASS (adapted): identity, sha256, own-read locator before merge |
| VI Honest claims | PASS: scout "direct" labels re-judged by umbrella definition; provisional direct marked pending re-review; ReproZip kept out of support |
| VII License/provenance | PASS: OA or author-repository copies only; PDFs outside git |
| II Offline / privacy | PASS: registry calls only; no personal data |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-073-c09-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/merge-record.md
├── checklists/requirements.md
└── tasks.md
docs/lab/paper/evidence/literature/C09.json              reason C09-R4: links, contrary, argument_note, (no_direct_search)
docs/lab/paper/evidence/literature/search-log-C09.jsonl  appended queries (tag RP-073)
docs/lab/paper/evidence/literature/screening-C09.csv     appended decisions
```
**Structure Decision**: edit only the C09-R4 object; last of the four serial writers.

## Complexity Tracking
None.
