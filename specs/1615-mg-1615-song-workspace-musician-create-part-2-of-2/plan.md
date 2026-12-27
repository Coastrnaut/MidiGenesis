# Implementation Plan: A long Unicode title gives a valid song folder

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a byte cap to the shared folder rule: `proposeFolderName` cuts to 80 characters (as today) and then to `kMaxFolderBytes` = 128 bytes at a
whole character (`mg::cutUtf8`), trims, and applies the same caps after the reserved-name suffix. Titles of 128 bytes or less keep today's
result. A new core check `unicode_title_folder_check` creates the proposed folders on disk and keeps the full title on a song. Test
`backlog.cap_0224.ac01_unicode_title_valid_folder`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/composer, src/core, src/workspace) | **Storage**: temporary folders in
the test; MemoryWorkspaceStore | **Testing**: `mg_test_program(mg_core_tests ...)` in tests/composer.cmake | **Target Platform**: Windows x64,
Linux, macOS CI | **Project Type**: library + check | **Performance Goals**: trivial | **Constraints**: Qt-free; outputs for titles of 128
bytes or less unchanged | **Scale/Scope**: 2 source files, 1 new test, 1 CMake block

## Code read

- src/composer/quickstart.cpp:124-138 `proposeFolderName`: reserved characters to '-', invalid UTF-8 cleared, `trimNameEnds`,
  `truncateChars(s, kMaxFolderChars)` (36-46, code points), empty -> `kUntitledFolder`, reserved device name -> stem + " song" + ext cut to
  80 characters again; no byte limit.
- include/midigenesis/composer/quickstart.h:30-34: `kMaxTitleBytes` 128 (the quick start refuses longer titles, quickstart.cpp:255-257),
  `kMaxFolderChars` 80, `kMaxWorkspacePathBytes` 240, `kUntitledFolder`.
- src/gui/ai_new_song_window.cpp:104-112: the AI new-song window proposes a folder from any title, adds " 2".." 99" when taken, and
  attaches the workspace with the full title (112) - the display title is separate from the folder.
- src/workspace/ids.cpp:176-177: a song title may be 1..256 bytes, so 80 characters of 4 bytes (320 bytes) are reachable there.
- include/midigenesis/core/file_names.h:18 `mg::cutUtf8(text, maxBytes)`; include/midigenesis/core/fs.h:7 `pathFromUtf8`.
- tests/composer.cmake:12-17 registers `core.composer_quickstart` (tests/core_standalone/composer_quickstart_check.cpp:81-95 pins today's
  folder names; all inputs there are under 128 bytes).

## Design

1. quickstart.h: `inline constexpr std::size_t kMaxFolderBytes = 128;  // MG-1615: bytes of a proposed folder name (Linux and macOS allow 255)`.
2. quickstart.cpp `proposeFolderName`: after `truncateChars(s, kMaxFolderChars)` add `s = trimNameEnds(mg::cutUtf8(s, kMaxFolderBytes));`;
   in the reserved branch cut the suffixed name the same way (characters, then bytes) so " song" is kept: cut the stem to
   `kMaxFolderBytes - (" song" + ext).size()` bytes first.
3. No caller changes; the GUI path gets the rule through the shared function.

## Constitution Check

- Platforms: one rule for all three platforms; Windows results unchanged for every title the quick start accepts (128 bytes or less) except the
  reserved-name case of FR-003; longer titles reach only the AI new-song window. Not a platform seam. PASS. Qt-free core. PASS. No stored field; existing folders untouched.
  PASS. Offline; no provider, spend or metric rows. PASS. GUI unchanged (no studio window split). Post-design: PASS.

## Project Structure

```text
include/midigenesis/composer/quickstart.h
src/composer/quickstart.cpp
tests/core_standalone/unicode_title_folder_check.cpp
tests/composer.cmake
```

## Complexity Tracking

None. About 1.5 h; no split.
