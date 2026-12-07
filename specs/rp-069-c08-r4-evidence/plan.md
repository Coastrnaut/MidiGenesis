# Implementation Plan: Evidence C08-R4 (canonicalization makes losses measurable)

**Branch**: `research/paper` (Spec Kit dir `rp-069-c08-r4-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-069-c08-r4-evidence/spec.md`

## Summary
Keep C08-R4's three counted direct links (Foscarin et al. 2019; Hajič jr. et al. 2016; Mayer et al. 2024) and the two
partial ones (MV2H, mir_eval), verify and merge the three scout-repro candidates (Nápoles et al. 2018 direct; Nápoles
López et al. 2019 MEC extended abstract, direct, flagged; Hentschel et al. 2025 indirect, experience statement) as
supporting links (revision 3, `merged_from: "scout-repro"`), and rewrite the argument note so the Nápoles works count
as one line, format-translation losses are said to be measured on symbolic music, and the poor-agreement and
no-generator-roundtrip concessions stay. Research data only; no product code.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: Crossref (DOIs 10.1145/3273024.3273027, 10.1038/s41597-025-04976-z), OpenAlex (bearer key
file, header only), the Music Encoding Conference 2019 abstracts page for the DOI-less abstract
**Storage**: `docs/lab/paper/evidence/literature/C08.json`, `lit/search-log-C08.jsonl`, `lit/screening-C08.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C08-R4 has >= 3 counted full-text links, >= 1 direct; every merged item
has revision 3, merged_from, cache_sha256 equal to the recomputed hash; argument_note <= 4 sentences
**Target Platform**: Windows shared checkout `C:/GIT/MidiGenesis` (shared with engineering; no git writes)
**Project Type**: research documentation (doc/research-only: no native build, no ctest)
**Performance Goals**: n/a
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 3 counted + 2 partial links, 3 candidates

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries; key never printed |
| V Evidence-backed delivery | PASS (adapted): merged only after identity, hash and locator checks; unreviewed until re-review |
| VI Honest claims | PASS: abstract flagged; experience statement labelled indirect; same-group works counted as one line; no-generator-roundtrip concession kept |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-069-c08-r4-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/evidence/literature/C08.json                          reason C08-R4 only (links, argument_note)
docs/lab/paper/evidence/literature/search-log-C08.jsonl              verification queries appended
docs/lab/paper/evidence/literature/screening-C08.csv                 one row per candidate (claim_reason C08-R4)
docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf  cached (shared with RP-068)
docs/pdf/repro-napoles-translation-mec2019.pdf       cached
docs/pdf/repro-annotated-corpus-scidata2025.pdf      cached
```
**Structure Decision**: edit only C08-R4 inside the shared per-claim file; sequential with RP-066..RP-068.

## Complexity Tracking
None.
