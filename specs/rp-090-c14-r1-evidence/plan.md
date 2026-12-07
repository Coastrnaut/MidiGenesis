# Implementation Plan: Evidence C14-R1 (musically relevant objectives can conflict)

**Branch**: `research/paper` (Spec Kit dir `rp-090-c14-r1-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-090-c14-r1-evidence/spec.md`

## Summary
Verify the three scout-eval candidates for C14-R1 (Scirea et al. 2017 MetaCompose, Wu et al. 2026, Caccia et al. 2020)
and merge those that pass into C14-R1 `links` (revision 3, `merged_from: "scout-eval"`, `music_domain`), keep the 2
counted links and Cideron as partial, and rewrite the argument note so it follows from counted or newly merged links,
concedes the joint-optimum and method-dependence objections and states the paper's own X7 weak-conflict result. Merged
links stay unreviewed, so the counted total stays 2 and the feature ends "implemented, awaiting re-review". Research
data only; no product code.

## Technical Context
**Language/Version**: Python 3 stdlib (run with `-I`) for checks; JSON/JSONL/CSV research files
**Primary Dependencies**: OpenAlex (bearer key file, header only), Crossref (`User-Agent: MidiGenesis-research/0.1`), arXiv PDF host (>= 3 s between fetches, 60 s on 429), `pdftotext` for reading locators
**Storage**: `docs/lab/paper/evidence/literature/C14.json`, `lit/search-log-C14.jsonl`, `lit/screening-C14.csv`; PDFs in gitignored `docs/pdf/`
**Testing**: Python -I validators: JSON parses; C14-R1 has >= 3 full-text links (2 counted + merged); every merged item has revision 3, merged_from, music_domain, cache_sha256 equal to the recomputed hash; argument_note <= 4 sentences
**Target Platform**: Windows shared checkout `C:/GIT/MidiGenesis` (engineering shares it; no git writes)
**Project Type**: research documentation (doc/research-only: no native build; governance/docs ctest only if the lead runs it)
**Performance Goals**: n/a (<= 60 OpenAlex searches across RP-090..RP-093)
**Constraints**: open access only; quotes < 15 words; writes only in the three lit files; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 3 existing links (2 counted), 3 candidates

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS: no product change; outbound only to scholarly registries allowed by the worker brief; key never printed |
| V Evidence-backed delivery | PASS (adapted): candidates merged only after identity, hash and locator checks; unreviewed until re-review |
| VI Honest claims | PASS: X7 near-zero correlations stated (neither conflict nor agreement); MetaCompose's asserted (not measured) conflict and Wu's combined-reward result recorded |
| VII License/provenance | PASS: PDFs outside git with sha256 and source URL; short quotes only |
| Native build gates | N/A: no C++/CMake change |

Post-design re-check: PASS, no violations.

## Project Structure
### Documentation (this feature)
```text
specs/rp-090-c14-r1-evidence/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/reason-evidence.md
├── checklists/
└── tasks.md
```
### Research artifacts touched (Phase B)
```text
docs/lab/paper/evidence/literature/C14.json              reason C14-R1 only (links, argument_note, no_direct_search if needed)
docs/lab/paper/evidence/literature/search-log-C14.jsonl  verification queries appended, tagged RP-090
docs/lab/paper/evidence/literature/screening-C14.csv     one row per screened candidate
docs/pdf/scirea2017-metacompose-gpem.pdf, arxiv-2511.17879.pdf, arxiv-1811.02549.pdf   cached (present)
```
**Structure Decision**: edit only C14-R1 inside the shared per-claim file; R2-R4 belong to RP-091..RP-093 and are
edited sequentially by the same worker, never concurrently. Any audit trace table stays inside this feature directory.

## Complexity Tracking
None.
