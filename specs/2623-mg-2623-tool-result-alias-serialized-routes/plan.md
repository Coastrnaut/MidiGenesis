# Implementation Plan: Withheld track names in the serialized next request on every route

**Branch**: `feat/g-privacy` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2623-mg-2623-tool-result-alias-serialized-routes/spec.md`

## Summary

A Qt test drives `mg::ai::runToolLoop` with a scripted model (`ScriptedModelProvider`) that calls `song_summary` and
then `song_notes`, behind `SongScopedProvider` (song tracks) and `PrivacyFilteredProvider` (default policy: names
withheld), with the real `orch::songClientTool` tools bound to a `CompositionState` snapshot of a planted song. The
scripted model records the next request; the test serializes it with `buildMessagesBody` (Claude Messages route) and
`buildChatCompletionsBody` (local route), parses both as JSON and searches the bytes. A second run with
`shareTrackNames` is the negative control. The Claude Code program provider is asked to send a tool turn and must
refuse with `cli.unsupported_request` before starting anything. If a leak is found, the privacy layer is fixed.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (tool loop, privacy layers, song tools); mg_qtsupport (route body builders, CLI provider)

**Storage**: none

**Testing**: `backlog.r8_350.ac01` (named test on mg_qt_tests `test_tool_result_alias_routes`); existing `test_privacy`,
`core.r6_tool_result_redaction`, `sent_names_check`

**Target Platform**: Windows x64 record; Linux/macOS development

**Project Type**: desktop studio with a Qt-free core

**Performance Goals**: n/a

**Constraints**: no provider contact, no process started; mg_core unchanged unless a leak is found

**Scale/Scope**: 1 test file, 1 CMake entry

## Constitution Check

I PASS. II PASS (core untouched or fixed Qt-free). III PASS (offline; no request sent). V PASS (scripted model).
VII PASS (privacy strengthened or proven). Post-design: PASS.

## Project Structure

```text
tests/qt/test_tool_result_alias_routes.cpp
tests/qt/CMakeLists.txt            # named test backlog.r8_350.ac01
src/ai/consent/privacy.cpp         # only if a leak is found
```

**Structure Decision**: Qt test, because the route body builders live in mg_qtsupport.

## Complexity Tracking

None.
