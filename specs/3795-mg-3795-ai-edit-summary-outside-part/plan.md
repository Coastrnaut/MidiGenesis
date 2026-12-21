# Implementation Plan: Outside changes in the AI edit summary (MG-3795)

**Branch**: `feat/g-studio-window-4` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The reply check of a whole-song change already knows every changed range. It now also reads which sections and
instruments the sentence names, and sorts the ranges into inside and outside. The preview text shows the part it
understood and the outside ranges, above the general list.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets | **Storage**: none added
**Testing**: `mg_core_tests ai_verbs_check` for the rule; `mg_studio_tests test_ai_verbs_gui changesOutsidePartListed` ->
`backlog.cap_0247.ac05_changes_outside_part_listed` (mock provider; no live call)
**Constraints**: the request text and its hash do not change; the proposal is not refused or altered

## Constitution Check

- Qt-free core: the rule is plain C++ in the AI verb module. PASS
- Person applies: the list informs, the person decides. PASS
- Offline default, provider payload: no request byte changes. PASS

## Project Structure

```text
include/midigenesis/ai/verbs.h      # VerbCheck::requestedPart, outsidePart
src/ai/verbs.cpp, verbs_internal.h  # namedPart(sentence, song)
src/ai/verb_reply.cpp               # whole-song check fills both
src/gui/ai_verb_preview.cpp         # the lines in the preview
tests/core/test_ai_verbs.cpp, tests/gui/test_ai_verbs_gui.cpp, tests/qt/CMakeLists.txt
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md).
Post-design constitution check: PASS.
