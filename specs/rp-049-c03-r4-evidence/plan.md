# Implementation Plan: Evidence C03-R4 (seeds, variance and reproducible exploration)

**Branch**: `research/paper` (Spec Kit dir `rp-049-c03-r4-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-049-c03-r4-evidence/spec.md`

## Summary
Verify and merge the two music-domain scout candidates (Gui et al. 2024 FAD; Retkowski et al. 2024 FMD) into C03-R4
links as indirect support for the "several sampled outputs" clause; run a logged search for a direct music seed
study and, if none, add `no_direct_search` (>= 6 queries, OpenAlex + Crossref); extend the Yuan et al. and
Bouthillier contrary entries with the review's nuances; rewrite the argument note. Research data only.

## Technical Context
**Language/Version**: Python 3 stdlib (`-I`); JSON/JSONL/CSV
**Primary Dependencies**: OpenAlex (W4392902957, W4405300913), Crossref DOI 10.1109/ICASSP48485.2024.10446663, arXiv 2311.01616 and 2412.07948
**Storage**: `lit/C03.json` (reason C03-R4), `lit/search-log-C03.jsonl`, `lit/screening-C03.csv`; PDFs in `docs/pdf/`
**Testing**: Python -I validators: >= 3 counted full-text links, >= 1 music link, merged items with revision 3,
merged_from and matching sha256, `no_direct_search` >= 6 queries over >= 2 sources (if 0 direct), argument_note <= 4 sentences
**Target Platform**: Windows shared checkout (no git writes)
**Project Type**: research documentation (no native build, no ctest)
**Performance Goals**: <= 15 OpenAlex searches for this reason; arXiv >= 3 s apart
**Constraints**: open access only; quotes < 15 words; Phase B waits for "proceed"
**Scale/Scope**: 1 reason, 4 existing links, 3 contrary entries, 2 candidates

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS |
| V Evidence-backed delivery | PASS (adapted): identity, hash, locator checks before merge; unreviewed until re-review |
| VI Honest claims | PASS: candidates scoped to the sample-count clause; small sampling-seed share conceded; X1 not counted as literature |
| VII License/provenance | PASS |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-049-c03-r4-evidence/  spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
docs/lab/paper/evidence/literature/C03.json              reason C03-R4 only
docs/lab/paper/evidence/literature/search-log-C03.jsonl  identity lookups + no-direct trail
docs/lab/paper/evidence/literature/screening-C03.csv     candidate and screened-hit rows
```
**Structure Decision**: sequential edit of one reason in the shared per-claim file.

## Complexity Tracking
None.
