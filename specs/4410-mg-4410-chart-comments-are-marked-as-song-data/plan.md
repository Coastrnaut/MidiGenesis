# Implementation Plan: The AI is told that song text is not an instruction (MG-4410)

**Branch**: `spec/next-consent` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4410-mg-4410-chart-comments-are-marked-as-song-data/spec.md`

## Summary

Part 1: the tab counts the comments before **Send**, and the program puts them back after Global change. Part 2, only after the owner's yes to both:
one sentence in three requests, and no comments in any of them; the program puts them back after Global change.

## Technical Context

**Language/Version**: C++20; Qt 6 only for the note

**Primary Dependencies**: none added

**Storage**: none changed

**Testing**: `tests/core/test_ai_verbs.cpp` with the four stored texts; `tests/gui/test_ai_verbs_gui.cpp` for the person's way;
`tests/gui/test_api_verb_route.cpp` for the second connection; named tests `backlog.mg_4410.*`

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: desktop program

**Performance Goals**: no visible delay for a chart of 400,000 bytes

**Constraints**: part 1 changes no sent byte; Create never changes

**Scale/Scope**: one function for comments, one check, one note, two pages

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, offline and Qt-free core: the rule is in the Qt-free part. PASS
- V, honest verification: stand-ins; the pages promise no safety from orders in texts. PASS
- VII, privacy and consent: nothing new is sent; in part 2 less. PASS
- Texts sent to an AI: unchanged in part 1; part 2 is stopped until the owner says yes. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4410-mg-4410-chart-comments-are-marked-as-song-data/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/comments.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/chart_text.h, src/mgl/chart_text.cpp   the comments of a chart text
src/ai/verb_reply.cpp                                          comments put back after Global change
include/midigenesis/ai/verbs.h, src/ai/verbs.cpp               the number (part 1); sentence and left-out comments (part 2)
src/gui/ai_verb_panel.cpp                                      the note
docs/guides/privacy-security.md, docs/guides/ai-composer.md
```

**Structure Decision**: one rule for comments beside the reader of charts; everything else asks it.

**Order**: part 1 at any time. Part 2 after the owner's yes, MG-4314 and MG-4323, and in one group with MG-4315.

## Complexity Tracking

None.
