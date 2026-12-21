# Implementation Plan: Applied, unverified edit difference (MG-3781)

**Branch**: `feat/g-studio-window-4` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

When the person applies an AI edit whose check has clauses not met or not checked, `AiVerbPanel` keeps a text built from
the same check the preview showed (section, bars, counts per lane, open clauses) in a label under the preview. The
label is re-evaluated when the host reports a song change and adds the "changed since" line when the branch head is no
longer the version the edit made.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets | **Storage**: none (view state only)
**Testing**: `mg_studio_tests test_ai_verbs_gui unverifiedEditDifference` -> `backlog.cap_0247.ac03_unverified_edit_difference`
(offscreen, mock provider replies from tests/fixtures/ai_verbs; no live call)
**Constraints**: no write, no send; the counts are the check's own (`VerbCheck::changes`), never computed twice

## Constitution Check

- Qt-free core: nothing added to mg_core. PASS
- Person applies: the difference appears only after the person's Apply; it changes nothing. PASS
- Offline default, no resend: no provider use. PASS

## Project Structure

```text
src/gui/ai_verb_preview.h/.cpp      # appliedDifferenceText(check, base): "" when every clause is verified
src/gui/ai_verb_panel.h/.cpp        # label aiVerbDifference, differenceText(), refreshed in refreshSong()
src/gui/studio_shell.cpp            # song published -> the panel's refreshSong()
tests/gui/test_ai_verbs_gui.cpp      # new slots; the fixtures and mock provider are already there
tests/qt/CMakeLists.txt             # registration
```

See [research.md](research.md), [data-model.md](data-model.md), [contracts/applied-difference.md](contracts/applied-difference.md),
[quickstart.md](quickstart.md). Post-design constitution check: PASS.
