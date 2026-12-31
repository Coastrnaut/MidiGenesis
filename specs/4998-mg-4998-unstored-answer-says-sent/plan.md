# Implementation Plan: An unstored first answer says that a request was sent

**Branch**: `feat/mg-4998-4999-claude-wait` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The AI context action window (`src/gui/context_action_dialog.cpp`) says "Not created: <reason>" when the end of an action can't be stored, also when requests had left, and its sentence about a waiting answer (MG-4448) names no request and no charge.
It takes the number of requests that left from the connection's reply and puts it in front of both. With no request sent the text stays "Not created: <reason>". GUI only.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (GUI only)
**Primary Dependencies**: mg_orchestration's ContextActionService (unchanged)
**Storage**: the song's SQLite store (unchanged); tests make its write fail with a trigger
**Testing**: Qt Test, offscreen (`tests/gui/test_mg4400_earlier_answers_listed.cpp`), stand-in model
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: desktop application
**Constraints**: no request is sent again by itself; core unchanged (MG-4400 core test firstStoreFails stays)
**Scale/Scope**: one window, about 20 lines of code, three test slots

## Constitution Check

- Qt-free core: untouched (GUI only). PASS
- Offline default / no silent resend: the change only shows text; no request is added or repeated. PASS
- Mocks never count as real models: the stand-in model is used in tests only. PASS
- Visible wording is a default, listed for the owner. PASS

## Project Structure

```text
src/gui/context_action_dialog.h / .cpp     # number of sent requests; the sentence before both texts
tests/gui/test_mg4400_earlier_answers_listed.cpp   # three new slots; the expected start of three texts of MG-4400/4448
tests/qt/CMakeLists.txt                    # registration (foreach of the mg4400 tests)
```

**Structure Decision**: extend the existing window and its MG-4400 test file; no new files of product code.

## Complexity Tracking

None.
