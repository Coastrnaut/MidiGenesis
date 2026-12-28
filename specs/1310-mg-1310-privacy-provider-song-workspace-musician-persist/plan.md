# Implementation Plan: Erased request words are gone from the song files (MG-1310)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

This is a test-only feature. One new studio test runs the person's real path:
1. Plan two briefs with unique words through `BriefPanel::planSong`.
2. Delete the first through `PromptHistoryPanel::eraseSelected`, with the confirmation accepted.
3. Close the song by destroying the `StudioDocument`.
4. Read `workspace.sqlite` and any `workspace.sqlite-wal` as plain bytes.

The copies found must equal the copies held in the song's stored draft blobs, which are read separately through a
read-only SQLite connection. The second brief must remain and stay reusable. A self-check plants a UI-only deletion
(the entry is hidden, nothing is erased) and a skipped overwrite, and requires the checker to flag both. No product
code changes.

## Technical Context

**Language**: C++20, Qt 6 Test (studio test runner `mg_studio_tests`).
**No window change**: nothing under src/gui changes (spec Assumptions; the folder name moved here on 2026-12-25).
**Code read** (all opened):
- `src/gui/brief_panel.cpp:262-284`. `planSong` saves the brief as a draft (`composer::saveForDispatch` →
  `ws::saveDraft`), then records the request (`composer::recordPrompt(..., "plan")`).
- `src/gui/prompt_history_panel.h:30-35` (`listedCount`, `selectSeq`, `eraseSelected`, `setConfirmHook`) and
  `src/gui/prompt_history_panel.cpp:39-58`.
- `src/composer/prompt_history.cpp:121-135` `erasePrompt`.
- `src/workspace_qt/sqlite_store.cpp:1631-1643`. The erase writes zero bytes in place over `prompt_text` and
  `brief_json`, then clears them.
- `sqlite_store.cpp:2004-2007` (`PRAGMA secure_delete = ON`, verified).
- `include/midigenesis/workspace/plan_bridge.h:63-83`. Drafts are a JSON bundle kept in a checkpoint's `draft` blob.
- `src/workspace/schema/0001*.sql:29-36` `blobs` (kind `draft`, raw `data`, content-addressed, so stored once per content).
- Existing tests:
  - `tests/workspace_qt/test_prompt_history_sqlite.cpp:66-106` erases through the API, truncates the log and reads the
    main file only. It has a `Raw` read-only helper at :36-56.
  - `tests/gui/test_prompt_history_panel.cpp:23-82` drives the panel and reads no bytes.
- Registration pattern for a named studio test: `tests/privacy_provider_r7.cmake` Qt guard (MG-2300 block,
  `mg_test_program(mg_studio_tests ...)` + mg_gui + offscreen environment).
**Constraints**: no product change; temporary local folders; no network or spend; Qt test with the offscreen platform.

## Constitution Check

- No product code: nothing in src/ changes. PASS.
- Replay: nothing stored changes behaviour. PASS.
- Privacy: this proves the MG-450 delete promise end to end and names the expected draft copies. PASS.
- No GUI split needed: the panel exists; the test only drives it. PASS.

## Project Structure

```text
tests/gui/mg1310_erase_bytes_test.cpp    new (not test_*, so not globbed; registered by name)
tests/privacy_provider_r7.cmake          registration in the Qt guard (links mg_gui, Qt6::Sql, Qt6::Test, Qt6::Widgets)
```

## Phases

- Phase 0: [research.md](research.md).
- Phase 1: [data-model.md](data-model.md), [contracts/byte-scan.md](contracts/byte-scan.md), [quickstart.md](quickstart.md).

## Complexity Tracking

None. About 1.5 hours; no split.
