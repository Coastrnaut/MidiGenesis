# Implementation Plan: MG-316 Research review gate

**Branch**: `worktree-agent-a1cfecdf36c802395` (feature `316-mg-316-research-review-gate`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Inventory every Round 3 source (S300 and above) in `docs/research/sources.json`, add the missing section-3 table
sources and further primary co-creation studies in S450-S469 (each verified by a read-only page fetch), and write
`docs/round3/research/research-review.md` containing: the source inventory with verification levels, a co-creation
study table, a decision-to-source map for plan sections 3-6, limitations, contradicting evidence and an
independent review of the other agents' Round 3 entries. A standard-library checker
`scripts/research_review_check.py` enforces the thresholds and traceability; a negative self-test mutates temp
copies. Both are registered in `tests/round3_research.cmake` (included from `tests/CMakeLists.txt`).

## Technical Context

**Language/Version**: Python 3.10+ standard library.
**Primary Dependencies**: reads `docs/research/sources.json`, `autocreator.md` (section 3 table URLs), the review.
**Storage**: docs/research/{sources.json, source-register.md}, docs/round3/research/research-review.md.
**Testing**: CTest `research.review_gate`, `research.review_gate_negative` (Release and core-only presets);
existing `governance.research_register` must keep passing.
**Target Platform**: any.
**Project Type**: research artifact plus checker.
**Performance Goals**: under 2 s.
**Constraints**: offline checker; web research read-only; no PDFs committed; no legal-clearance wording.
**Scale/Scope**: about 50-70 Round 3 sources, about 40 decisions.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: no C++ change; CTest registration only. |
| II Offline core | Pass: checker never touches the network. |
| V Test-first | Pass: red-phase log before the review exists; negative suite per rule. |
| VI Honest claims | Pass: verification levels stated; abstract-only and bibliographic entries flagged; no fabricated listening or user results. |
| VII Provenance | Pass: every new source has URL, access date, locator, paraphrase and limits; no copied text beyond short quotes. |
| Studio 2.0 | Pass: decisions trace to approved plan sections; no approved decision is changed. |

Post-design re-check: pass.

## Project Structure

```text
docs/research/sources.json                 # + S450..S469 (append only), feature_map entries for MG-316
docs/research/source-register.md           # rendered rows for the new sources
docs/round3/research/research-review.md    # the review (owned by MG-316)
scripts/research_review_check.py           # check
tests/scripts/test_research_review_check.py
tests/round3_research.cmake                # research.review_gate, research.review_gate_negative
tests/CMakeLists.txt                       # one include line
.autonomy/evidence/MG-316/                 # red-phase, checker and ctest logs
```

## Complexity Tracking

No violations.
