# Implementation Plan: Main text box creates a song through Create on every provider

**Branch**: `feat/mg-3660-factory-route` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3660-mg-3660-factory-textbox/spec.md`

## Summary

The simple compose page's Create probes the chosen verb route (MG-3655 named routes: `cli` before `api`). A transport
opens the AI verbs panel with Create and the sentence (MG-3589 T010 path, now for both routes). A chosen route without a
transport refuses `ai.backend.unavailable` naming the AI and the reason (supplied by the shell) and shows a separate
"Make an offline song instead" button; only that button, or no AI chosen, starts the offline job, whose note says it was
made offline. With no song workspace open, the shell opens a new-song window: an AI verbs panel over an in-memory staging
song; Apply of a valid Create reply makes a new song folder, attaches the document there and imports the chart.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (src/gui only)

**Primary Dependencies**: AiVerbPanel (MG-3589), the verb routes (MG-3655), workspace chart import (MG-3598),
composer quick-start folder rules

**Storage**: the new song folder (a song workspace) created only on Apply; nothing before

**Testing**: offscreen QtTest rows in tests/gui/test_simple_mode.cpp; stub transports and the scripted mock only

**Target Platform**: Windows x64 (record), Linux and macOS development

**Project Type**: desktop application

**Performance Goals**: no new waits; Create stays a single click to a prepared preview

**Constraints**: no silent fallback, no send before confirm, no project written before a valid reply, Qt-free core untouched

**Scale/Scope**: one page, one shell handler, one new window class

## Constitution Check

- II/III: no outbound connection without the person's choice and consent; no silent fallback or switch. PASS.
- V: offscreen GUI rows with stubs and mocks only. PASS.
- Studio 2.0: the new song is one durable workspace, written by one validated commit (chart import) after Apply. PASS.

Post-design re-check: PASS.

## Project Structure

```text
src/gui/simple_compose_page.h/.cpp   # route-or-refuse, offline button, createOffline(), unavailable-reason seam
src/gui/ai_new_song_window.h/.cpp    # staging song + AI verbs panel; Apply -> new folder, attach, import
src/gui/studio_shell.h/.cpp          # handler: panel when a song is open, new-song window otherwise; reason supplier
tests/gui/test_simple_mode.cpp       # rows for every case
```

**Structure Decision**: the page keeps the decision; the shell owns windows and folders.

## Complexity Tracking

None.
