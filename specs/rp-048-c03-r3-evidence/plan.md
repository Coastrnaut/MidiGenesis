# Implementation Plan: Evidence C03-R3 (algorithm families have differing inductive biases)

**Branch**: `research/paper` (Spec Kit dir `rp-048-c03-r3-evidence`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-048-c03-r3-evidence/spec.md`

## Summary
Verify the three scout-music candidates (Brown 2004, Collins et al. 2015, Hsu and Greer 2023) by identity, cached
PDF hash and a personal read of each locator; merge the verified ones into C03-R3 `links` (revision 3,
`merged_from: "scout-music"`); set the narrative reviews to indirect; rewrite the argument note around the primary
comparisons and their limits. Research data only.

## Technical Context
**Language/Version**: Python 3 stdlib (`-I`); PDF text via the cached `.txt` extractions or a stdlib-free reader already used by the paper toolchain
**Primary Dependencies**: OpenAlex (W1573864769, W1968754505, W4386840110), Crossref DOIs 10.1017/S1355771804000275 and 10.1017/S0890060414000687, arXiv 2309.08027
**Storage**: `lit/C03.json` (reason C03-R3), `lit/search-log-C03.jsonl`, `lit/screening-C03.csv`; PDFs in `docs/pdf/`
**Testing**: Python -I validators: >= 3 counted full-text links, >= 1 direct primary comparison; merged items have revision 3, merged_from, matching sha256; argument_note <= 4 sentences
**Target Platform**: Windows shared checkout (no git writes)
**Project Type**: research documentation (no native build, no ctest)
**Performance Goals**: 3 identity lookups; no new searches needed
**Constraints**: open access only (Brown via QUT author manuscript; Collins via Cambridge OA PDF; arXiv); quotes < 15 words
**Scale/Scope**: 1 reason, 3 existing links, 3 candidates

## Constitution Check
| Principle | Status |
|---|---|
| II Offline core / VII privacy | PASS |
| V Evidence-backed delivery | PASS (adapted): locators read by the worker, not taken from the scout |
| VI Honest claims | PASS: reviews downgraded to indirect; small and qualitative studies flagged |
| VII License/provenance | PASS: author manuscript version recorded; PDFs outside git |
| Native build gates | N/A |

Post-design re-check: PASS.

## Project Structure
```text
specs/rp-048-c03-r3-evidence/  spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
docs/lab/paper/evidence/literature/C03.json              reason C03-R3 only
docs/lab/paper/evidence/literature/search-log-C03.jsonl  identity lookups
docs/lab/paper/evidence/literature/screening-C03.csv     3 rows
```
**Structure Decision**: sequential edit of one reason in the shared per-claim file.

## Complexity Tracking
None.
