# Implementation Plan: Evidence C08-R2 (explicit MIDI timing makes onset order and beats computable)

**Branch**: `research/paper` (Spec Kit dir `rp-067-c08-r2-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-067-c08-r2-evidence/spec.md`

## Summary
Keep C08-R2's three counted links (Raffel and Ellis 2016 direct; Huang and Yang 2020 and Fradet et al. 2023 indirect),
verify and merge the scout-repro candidate Bittner et al. 2019 (mirdata, ISMIR) as an indirect analogy link (revision
3, `merged_from: "scout-repro"`), and rewrite the argument note so mirdata appears only as an audio-annotation analogy
and the metrical-level counterevidence stays conceded. Research data only; no product code.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: DataCite/Zenodo (DOI 10.5281/zenodo.3527749, record 3527750), OpenAlex (bearer key file,
header only), Crossref if indexed
**Storage**: `docs/lab/paper/evidence/literature/C08.json`, `lit/search-log-C08.jsonl`, `lit/screening-C08.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C08-R2 has >= 3 counted full-text links, >= 1 direct; merged item has
revision 3, merged_from, cache_sha256 equal to the recomputed hash; argument_note <= 4 sentences
**Target Platform**: Windows shared checkout `C:/GIT/MidiGenesis` (shared with engineering; no git writes)
**Project Type**: research documentation (doc/research-only: no native build, no ctest)
**Performance Goals**: n/a
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 3 counted links, 1 candidate

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries; key never printed |
| V Evidence-backed delivery | PASS (adapted): merged only after identity, hash and locator checks; unreviewed until re-review |
| VI Honest claims | PASS: analogy labelled indirect with "audio annotations, not MIDI" kept; metrical-level limit conceded |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-067-c08-r2-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched
```text
docs/lab/paper/evidence/literature/C08.json              reason C08-R2 only (links, argument_note)
docs/lab/paper/evidence/literature/search-log-C08.jsonl  verification queries appended
docs/lab/paper/evidence/literature/screening-C08.csv     one row for the candidate
docs/pdf/repro-mirdata-ismir2019.pdf     cached PDF (gitignored; already present)
```
**Structure Decision**: edit only C08-R2 inside the shared per-claim file; sequential with RP-066, RP-068, RP-069.

## Complexity Tracking
None.
