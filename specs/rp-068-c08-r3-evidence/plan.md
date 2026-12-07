# Implementation Plan: Evidence C08-R3 (MusicXML captures notated structure)

**Branch**: `research/paper` (Spec Kit dir `rp-068-c08-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-068-c08-r3-evidence/spec.md`

## Summary
Keep C08-R3's three counted links (MusPy and Partitura direct; music21 indirect), verify and merge the scout-repro
candidate Nápoles, Vigliensoni and Fujinaga 2018 ("Encoding Matters", DLfM) into C08-R3 `contrary` (revision 3,
`merged_from: "scout-repro"`) with a bearing on exporter dependence, and rewrite the argument note so it concedes that
faithful structure depends on the exporter while attributing the playback clause only to the counted MusPy comparison (decision record in spec). Research data
only; no product code.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: Crossref (DOI 10.1145/3273024.3273027), OpenAlex (bearer key file, header only); author copy
at the candidate's source URL
**Storage**: `docs/lab/paper/evidence/literature/C08.json`, `lit/search-log-C08.jsonl`, `lit/screening-C08.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C08-R3 has >= 3 counted full-text links, >= 1 direct; merged contrary
entry has revision 3, merged_from, bearing, cache_sha256 equal to the recomputed hash; argument_note <= 4 sentences
**Target Platform**: Windows shared checkout `C:/GIT/MidiGenesis` (shared with engineering; no git writes)
**Project Type**: research documentation (doc/research-only: no native build, no ctest)
**Performance Goals**: n/a
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 3 counted links, 1 contrary candidate

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries; key never printed |
| V Evidence-backed delivery | PASS (adapted): merged only after identity, hash and locator checks; unreviewed until re-review |
| VI Honest claims | PASS: direct counterevidence recorded and conceded; playback clause attributed only to the counted MusPy comparison (spec decision record) |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-068-c08-r3-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/evidence/literature/C08.json                         reason C08-R3 only (contrary, argument_note)
docs/lab/paper/evidence/literature/search-log-C08.jsonl             verification queries appended
docs/lab/paper/evidence/literature/screening-C08.csv                one row for the candidate (claim_reason C08-R3)
docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf cached PDF (gitignored; already present; shared with RP-069)
```
**Structure Decision**: edit only C08-R3 inside the shared per-claim file; sequential with RP-066, RP-067, RP-069.

## Complexity Tracking
None.
