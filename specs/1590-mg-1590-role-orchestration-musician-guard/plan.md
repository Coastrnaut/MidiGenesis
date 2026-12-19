# Implementation Plan: Composer session status matches the real save outcome (MG-1590)

**Branch**: `feat/w1-g025-roles` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`ComposerSessionService::persist()` reports a failed save on every path (the restored path included) through one
helper that appends "(session not saved: <code>)". The restored approve/reject paths and the idle cancel path set their
status after the save and state the outcome in words. An offscreen studio test holds a real write lock on the song file.

## Technical Context

**Language/Version**: C++20 (MSVC) | **Primary Dependencies**: Qt 6 Widgets (studio), mg_core | **Storage**: the song
workspace's draft (existing) | **Testing**: QtTest offscreen `test_composer_save_status`, registered as
`backlog.cap_0215.ac01_status_text_matches_outcome` | **Target Platform**: Windows x64 of record | **Project Type**:
desktop application | **Constraints**: no change to records or decisions; mg_core untouched | **Scale/Scope**: 1 source
file, 1 test

## Constitution Check

- II/VI honest outcomes: a failed save is never shown as saved. PASS.
- V proportionate verification: one offscreen test with a real lock. PASS.
- Studio 2.0: save failures are announced, no silent loss. PASS.

## Project Structure

```text
src/gui/composer_session.{h,cpp}           # persist outcome, decision and cancel statuses
tests/gui/test_composer_save_status.cpp    # new offscreen test
tests/composer.cmake                       # registration (RESOURCE_LOCK qt-offscreen)
```

**Structure Decision**: existing studio service; no new library.

## Complexity Tracking

None.
