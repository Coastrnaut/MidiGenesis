# Implementation Plan: The privacy notice shows when it is out of date and can be read again

**Branch**: `feat/mg-3940-3946-studio-parts` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3942-mg-3942-studio-notice-refresh/spec.md`

## Summary

The AI settings page (MG-591) keeps the `PrivacySummary` it last showed. A check compares it with the current inputs
through the core `noticeStaleIds` (MG-2356) when the page is shown, every 2 s while visible and on request; a difference
shows a mark naming the changed lines and posts one polite alert. "Refresh notice" rebuilds the notice (the existing
`refreshPrivacy`) and clears the mark. Text only: no network, no detection, no key read.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 Widgets (studio); mg_core `describeWhatIsSent`, `privacySummaryText`, `noticeStaleIds`
(include/midigenesis/ai/privacy_summary.h) and `qt::privacyInputFor` used as they are
**Storage**: none new
**Testing**: QtTest offscreen, new `tests/gui/test_ai_settings_notice_refresh.cpp` (tests/gui glob, mg_studio_tests), a
mutable planted policy through `AiSettingsDeps::privacyPolicy`, counting detection runner and key tester, in-memory
credential store, temporary settings file
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged
**Project Type**: desktop application (studio)
**Performance Goals**: one check is text only (well under 10 ms); the 2 s timer runs only while the page is visible
**Constraints**: mg_core unchanged and Qt-free; no outbound connection
**Scale/Scope**: one page change, one test file

## Constitution Check

- I Native toolchains: no new tool. PASS
- II Local-first, offline, deterministic core: no core change; the check never contacts anything. PASS
- III Modular, safe optional integrations: page-local addition; existing behaviour kept. PASS
- IV MIDI correctness: not touched. PASS
- V Proportionate verification: one offscreen test file for every FR and SC; the existing page test stays. PASS
- VI Honest quality: the page says when its notice is out of date instead of showing it as current. PASS
- VII Privacy: no key read, nothing sent, no new data. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/3942-mg-3942-studio-notice-refresh/  spec, plan, research, data-model, quickstart, tasks, contracts/, checklists/
src/gui/ai_settings_page.h     # shown_ summary, checkNotice(), noticeMark(), noticeStaleNames(), refresh button
src/gui/ai_settings_page.cpp   # mark label, Refresh notice button, 2 s timer while visible, alert once per new state
tests/gui/test_ai_settings_notice_refresh.cpp   # new offscreen test
```

**Structure Decision**: page-local change; no new target.

## Complexity Tracking

None.
