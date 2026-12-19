# Implementation Plan: Every role profile can be chosen and act in the AI song flow (MG-1589)

**Branch**: `feat/w1-g025-roles` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1589-mg-1589-role-orchestration-musician-create-part-2/spec.md`

## Summary

The coordinator's runnable table gains `harmony_specialist`, `percussion_specialist`, `counterpoint_specialist`,
`expression_specialist` and `genre_specialist` (proposal stage, opt-in), each running its existing offline review and
logging its findings; `coordinator` becomes a listable role that adds no step but logs a coordination note. A Qt-free
role-choice model (`aiSongRoleChoices`, `aiSongRolesFor`) gives the AI song flow 20 choices and the ordered list a choice
produces. The AI song flow panel shows one checkbox per role; approval passes the chosen list (and a brief from the
plan when `lead_composer` is chosen) to the composer session. Defaults are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core (orchestration), Qt 6 Widgets for the studio panel only

**Storage**: none new (the existing composer resume record already stores the session's roles)

**Testing**: Qt-free check program in mg_core_tests (`backlog.cap_0214.ac02_all_20_roles_in_song_flow`), QtTest
offscreen studio test `test_ai_song_flow_roles`

**Target Platform**: Windows x64 of record; Linux/macOS build the same sources

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: an offline session with all 20 roles runs in seconds on the fixture song

**Constraints**: mg_core never links Qt; offline by default; defaults and every existing output unchanged

**Scale/Scope**: 20 roles; about 6 source files touched

## Constitution Check

- I Native toolchains: C++/CMake only. PASS.
- II Local-first, deterministic core: new roles run offline reviews, deterministic; no Qt in mg_core. PASS.
- III Safe optional integrations: provider use unchanged (same consent, budget and tool policy). PASS.
- V Proportionate verification: one Qt-free check plus one offscreen studio test; targeted area tests. PASS.
- VI Honest quality: a chosen role that did not run is still named "not run" by the MG-3517 list; no quality claim. PASS.
- Studio 2.0 human control: roles only stage proposals or findings; approval stays the person's. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1589-mg-1589-role-orchestration-musician-create-part-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/session-roles.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/coordinator.h, specialist_stage.h
src/orchestration/coordinator.cpp                     # runnable table, opt-in flag, five reviews, coordinator note
src/orchestration/specialists/specialist_stage.cpp    # aiSongRoleChoices / aiSongRolesFor
src/gui/ai_song_flow.{h,cpp}                          # role choice per role, approval uses it
src/gui/composer_session.{h,cpp}                      # StartParams::leadBrief for plan-text runs
tests/core_standalone/all_roles_song_flow_check.cpp   # new Qt-free check
tests/gui/test_ai_song_flow_roles.cpp                 # new offscreen test
tests/ai_song_flow.cmake                              # registration
```

**Structure Decision**: existing core/studio split; no new library.

## Complexity Tracking

None.
