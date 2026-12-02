# Implementation Plan: MG-583 AI-first onboarding research

**Branch**: `583-mg-583-ai-first-onboarding-research` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/583-mg-583-ai-first-onboarding-research/spec.md`

## Summary

A research-only feature. It reads official and primary sources (read-only page fetches on 2026-12-01) about first-run
onboarding, AI connection flows (key entry, model list, model metadata, local server detection), tabbed and workspace
layouts, command palettes, panel discoverability and progressive disclosure, guided empty states, and the fallback and
error states of AI features. It writes `docs/round4/research/onboarding-and-ia.md` (findings per topic, owner-decision
map, decision table `R4-D01..`, conflicts, limits), registers 20 new sources S990..S1009 in the register and the
research-review inventory, reuses already registered sources by ID (HAX S310/S311/S840/S842, NN/g S381/S672/S674/S675/
S396/S398/S864, Anthropic S403/S400/S531, LM Studio S461/S417/S418/S419, Windows Terminal S725, Ableton S678), and adds
`scripts/round4_research_check.py` with CTest `docs.round4_research_mg583` plus a negative self-test. The register
checkers learn the four-digit source range and Round 4 feature IDs.

## Technical Context

**Language/Version**: Python 3.10+ standard library (checker); Markdown/JSON documents
**Primary Dependencies**: `docs/research/sources.json` (register), `docs/round4/round4-plan.md` (feature IDs)
**Storage**: repository files only
**Testing**: CTest (`docs.round4_research_mg583`, `docs.round4_research_negative`), `scripts/research_check.py`, `scripts/research_review_check.py`, existing `governance.research_register` self-test
**Target Platform**: Windows x64 and hosted CI (offline)
**Project Type**: documentation + governance checker
**Performance Goals**: checker under 5 s
**Constraints**: no network at test time; no native code change; IDs only S990..S1009; no fabricated user research; paraphrase only
**Scale/Scope**: 7 topics, 5 owner decisions, about 25 decisions, 20 new sources

## Constitution Check

| Principle | Status |
|---|---|
| II Offline | pass: no provider contacted; read-only documentation fetches at research time only; checker is offline |
| V Evidence-backed delivery | pass: red-phase log of the checker before the note exists; CTest registration; logs in `.autonomy/evidence/MG-583/` |
| VI Honest claims | pass: no user research; NN/g and vendor docs labelled as such; contradictions and limits recorded |
| VII Provenance | pass: every source with URL, access date, locator, paraphrased claim, limits; nothing copied or downloaded into the repo |
| Core Qt/network-free | pass: no C++ change |

Post-design re-check: no violations. One documented tension: OD-R4-1 (offer an LLM by default) versus the current
offline-default rule in CLAUDE.md/constitution; this feature only records the design implication and assigns the
policy change to MG-585 (owner amendment already recorded in the Round 4 plan).

## Project Structure

### Documentation (this feature)

```text
specs/583-mg-583-ai-first-onboarding-research/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/round4-research-check.md
└── checklists/requirements.md, checklists/research.md
```

### Source Code (repository root)

```text
docs/round4/research/onboarding-and-ia.md        # new research note
docs/research/sources.json, source-register.md   # +S990..S1009, feature_map MG-583 (+ owners)
docs/round3/research/research-review.md          # inventory rows for S990..S1009
scripts/round4_research_check.py                 # new checker (feature table, MG-583 first)
scripts/research_check.py, research_review_check.py   # accept S\d{3,4}; Round 4 features MG-582..MG-610
tests/scripts/test_round4_research_check.py      # negative self-test
tests/scripts/test_research_check.py             # adjust beyond-range IDs to MG-611; 4-digit ID cases
tests/round4_research.cmake, tests/CMakeLists.txt  # CTest registration
```

**Structure Decision**: follow the Round 3 research pattern (one note per feature, shared register, feature-table
checker) under a new `docs/round4/research/` folder and a Round 4 checker so later Round 4 research can add entries.

## Complexity Tracking

None.
