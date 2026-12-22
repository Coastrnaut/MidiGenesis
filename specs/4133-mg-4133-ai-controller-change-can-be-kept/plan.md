# Implementation Plan: A paid AI edit that changes only controllers or bends can be kept and applied (MG-4133)

**Branch**: `fix/mg-4132-4133-candidates` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4133-mg-4133-ai-controller-change-can-be-kept/spec.md`

## Summary

The store's keep uses MG-4132's whole-song rule (specs/4132-mg-4132-candidate-undo-sees-every-change/contracts/
candidate-store-whole-song.md): `candidate.unchanged` only when the result equals its base in everything except the id
counter ("this candidate changes nothing in the song"); a result that differs besides notes gets `resultContent` in its
record. The AI verb panel says "Kept as candidate <id> (changes: <kinds>)", and on any store refusal it keeps the preview
of the checked reply with "Not kept (<code>): <reason>", Apply off and Cancel on; nothing is sent again.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)

**Primary Dependencies**: mg_core (CandidateStore, shared with MG-4132); Qt 6 Widgets (AiVerbPanel, AiVerbPreview).

**Storage**: the saved candidate record's optional `resultContent` (MG-4132 data model).

**Testing**: core.candidate_records (store keep cases), test_ai_verbs_gui (offscreen panel with stand-in replies from the
scripted mock provider: a controller-only and a bend-only reply, a no-op, a duplicate), tests/mgl/chart_patch_check.cpp
(the controller-only patch of `studio chart patch` is now staged).

**Target Platform**: Windows x64 (record), Linux and macOS through CI.

**Project Type**: desktop studio with a Qt-free core.

**Performance Goals**: none beyond MG-4132's.

**Constraints**: mg_core Qt-free; the panel never resends; the reply check (src/ai/verbs.cpp) is unchanged; no live
model (mock transport only).

**Scale/Scope**: src/generators/candidate_record.cpp (keep), src/gui/ai_verb_panel.cpp, src/gui/ai_verb_preview.cpp/.h,
two reply fixtures, tests above.

## Constitution Check

- II Offline core: the rule is in mg_core, deterministic. PASS
- III Safe integrations: mock transport only in tests; no automatic resend (Round 3 rule). PASS
- V Honest verification: stand-in replies on the panel's path with planted faults (research.md). PASS
- VI No unsupported claims: no real model is called. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4133-mg-4133-ai-controller-change-can-be-kept/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/ai-verb-keep.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/generators/candidate_record.cpp             # keep: whole-song unchanged rule (MG-4132's functions)
src/gui/ai_verb_panel.cpp                       # kept line names the kinds; refusal keeps the preview
src/gui/ai_verb_preview.cpp / .h                # show(check, note, keptOk): Apply off when not kept
tests/fixtures/ai_verbs/replies/section_controller.txt, section_bend.txt   # new stand-in replies
tests/gui/test_ai_verbs_gui.cpp                 # new cases (AC-1..3)
tests/core_standalone/candidate_record_check.cpp
tests/mgl/chart_patch_check.cpp                 # controller-only patch now staged, in process and through `studio chart patch` (cli mode)
```

**Structure Decision**: one rule in the store; the panel only reports it.

## Complexity Tracking

None.
