# Implementation Plan: An AI that writes melodies is told the strong-beat rule

**Branch**: `feat/specs-done-b-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done under MG-625 and MG-628 and is on main (89f1c1d619). This plan names the code and the
tests.

## Technical Context

**Language/Version**: C++20, Qt-free core

**Where it is** (texts in `src/orchestration/prompt_kit.cpp`):

| Part | Place |
|---|---|
| Hooks: rules 2 (strong beats) and 3 (weak beats) | `kMelodySystemV2`, sent by `providerHooks()` in `src/orchestration/specialists/melody_specialist.cpp` |
| Song plan, default version 2: rule 6 | `kPlanSystemV2`, composed by `composedPlanSystemPrompt()` |
| Melody part's comment role | `kRoleMelody`, put in by `roleCommentarySystem()`, sent from `src/orchestration/specialists/specialist_util.cpp` |
| Whole guide in the plan (version 3, off by default) | `kSongwriterGuide` |

**Testing**:

- `core.prompt_kit`: the hook request carries the exact hook text and the chord of each beat; each text has a fixed hash.
- `core.songwriter_guide`: the plan request carries the exact plan text, version 2 is the default, and each part's comment
  role gets its rules.

**Constraints**: offline; the checks use stand-in providers.

## Constitution Check

No product, test or build file changes, so no principle is touched; no claim about better melodies is made (Principle VI).
Specs have one home: this folder links to the specs of MG-625 (`specs/625-mg-625-prompt-kit-in-the-product`) and MG-628 and
copies nothing from them. Passes before and after design.

## Project Structure

```text
specs/2793-mg-2793-extends-mg-628-songwriter-guide-in-role-prompts/
├── spec.md
├── plan.md
├── research.md
├── quickstart.md
├── tasks.md
└── checklists/
```

No data model (no data) and no contract of its own.

## Complexity Tracking

None.
