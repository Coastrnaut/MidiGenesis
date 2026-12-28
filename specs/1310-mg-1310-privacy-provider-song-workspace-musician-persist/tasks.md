# Tasks: Erased request words are gone from the song files (MG-1310)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/byte-scan.md
**Tests**: this feature is a test (no product change).

**CTest regex**: `^backlog\.cap_0024\.|^test_prompt_history_sqlite$|^test_prompt_history_panel$`

**Planted faults** (inside the new test, as self-checks of the checker):
- PF-1 UI-only deletion: the entry is hidden (panel filter) and never erased. After close, `count(files, A) > expected(A)` must hold. The test fails if the checker does not report it.
- PF-2 skipped overwrite (reported, not a pass condition): on a copy of the closed song, `PRAGMA secure_delete=OFF` and `UPDATE prompt_history SET prompt_text='', brief_json=''` without the zero overwrite. The copy count is printed.

## Phase 1: Setup

- [x] T001 Re-read `src/gui/brief_panel.cpp:262-284`, `src/gui/prompt_history_panel.h:30-35`, `src/workspace_qt/sqlite_store.cpp:1631-1643,2004-2007`, `tests/workspace_qt/test_prompt_history_sqlite.cpp:36-106`, `tests/gui/test_prompt_history_panel.cpp:23-82` and the MG-2300 block of `tests/privacy_provider_r7.cmake`.

## Phase 2: Foundational

- [x] T002 In `tests/gui/mg1310_erase_bytes_test.cpp` write the helpers from `contracts/byte-scan.md`:
  - `count(bytes, word)`: non-overlapping exact byte matches.
  - `files(dir)`: `workspace.sqlite` plus `workspace.sqlite-wal` when present.
  - `expected(dir, word)`: summed over `SELECT data FROM blobs WHERE kind = 'draft'` through a read-only `QSqlDatabase` connection, opened only after close.

## Phase 3: User Story 1 - deleting a request's words removes them from the files (P1) MVP

- [x] T003 [US1] Delete case:
  1. In a `QTemporaryDir`, use a scoped `StudioDocument` with `attachWorkspace` and a `BriefPanel`.
  2. `setBrief` A = "Quokka theremin nocturne 7741 over glass", then `planSong`.
  3. `setBrief` B = "Second idea with bright brass and strings", then `planSong`.
  4. In `PromptHistoryPanel`, `setConfirmHook` to return true, `selectSeq(A's seq)`, `eraseSelected`.
  5. Destroy the document.
  6. Assert `count(files, A) == expected(A)` and `expected(A) >= 1` (the draft copy; the bundle holds A verbatim because
     A has no character JSON escapes, Clarifications Q3). Assert `count(files, B) >= 1`, and that B's raw history row
     has `prompt_text` containing B (FR-003), not only its draft.
  7. The raw row of A has `prompt_text = ''`, `brief_json = ''` and `erased_at` set.
- [x] T004 [US1] Keep and cancel cases:
  - Reopen the song; `composer::reusePrompt` of B succeeds.
  - With a fresh song and `setConfirmHook` returning false, A's history entry keeps its words: the raw row's `prompt_text` contains A after close.
- [x] T005 [US1] No-draft case: record A with `composer::recordPrompt` only (as `test_prompt_history_sqlite`), delete it through the panel, close. Assert `expected(A) == 0` and `count(files, A) == 0`.
- [x] T006 [US1] PF-1 and PF-2 as above. The test prints "mg1310_erase_bytes: OK" only when PF-1 is caught and every case holds.
- [x] T007 [US1] Register in the Qt guard of `tests/privacy_provider_r7.cmake`:
  - `mg_test_program(mg_studio_tests mg1310_erase_bytes "${CMAKE_CURRENT_SOURCE_DIR}/gui/mg1310_erase_bytes_test.cpp")`.
  - Link `mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Sql`; AUTOMOC ON; `mg_apply_flags`.
  - Test `backlog.cap_0024.ac01_erased_words_absent_db_wal`, PASS "mg1310_erase_bytes: OK", TIMEOUT 300, with the offscreen environment of the MG-2300 block.

## Phase 4: Polish

- [x] T008 (group-logs/g19/b9.log build rc 0; t7.log, 2026-12-24 18:26: the 3 tests of the regex passed. FR-006: `git diff --stat d32d585a9e^ d32d585a9e` lists only tests/gui/mg1310_erase_bytes_test.cpp and tests/privacy_provider_r7.cmake, and the record commits 053d351f17 and b6125b5152 change no file under src or include. The group branch also held other features, so the check is made per commit and not as `git diff main -- src`. The two MG-450 test files were last changed by 314c6b504d, before this feature) Build through the build token and run the regex through the test token. Confirm the MG-450 tests are unchanged and nothing in src/ changed (`git diff --stat main -- src` is empty).

## Dependencies

T001 → T002 → T003 → T004 ‖ T005 → T006 → T007 → T008.

## Parallel

T004 and T005 are separate test functions in the same file. Write them one after the other.

## Strategy

8 tasks, all US1. About 1.5 h; no split. MG-1311 AC-2 later lists the same draft copies to the person.
