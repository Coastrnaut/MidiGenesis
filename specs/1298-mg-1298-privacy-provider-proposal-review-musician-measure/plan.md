# Implementation Plan: Find and erase personal words in the prompt history beyond ASCII (MG-1298)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The MG-450 prompt history (include/midigenesis/composer/prompt_history.h, src/composer/prompt_history.cpp) matches with
`lowerAscii` (prompt_history.cpp:15) inside `promptMatches` and erases one entry per write with `erasePrompt`
(prompt_history.cpp:127, store `StoreTransaction::erasePrompt`, store.h:530). This feature switches `promptMatches` to
the shared one-to-one case folding `mg::text::containsFolded` (include/midigenesis/core/text_fold.h, owned by MG-1328),
and adds two functions: `previewPromptErase` (read-only; matches, duplicate marks by identical `briefJson`, unreadable
entries, an 80-character excerpt and a fingerprint of the matched sequence numbers) and `eraseMatchingPrompts` (person
only; recomputes the matches inside one write transaction, refuses `composer.history.stale` when the fingerprint
differs, then calls the existing store `erasePrompt` for each entry and commits once). No store, schema or migration
change: the existing `prompt_history` table and `erasePrompt` already erase text and keep a dated marker.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core composer (`prompt_history.h`, `brief.h` `SongBrief`, `parseBrief`), workspace store
(`PromptRecord` store.h:352, `promptHistory()`, `erasePrompt`), `core/text_fold.h` (MG-1328), `core/hash.h` (SHA-256 for
the fingerprint)
**Storage**: unchanged (prompt_history table, migration 0008); no new field
**Testing**: new program `history_erase_check` (tests/core_standalone/) registered in tests/privacy_provider.cmake as
`backlog.cap_0012.ac01_history_erase_beyond_ascii`; the existing `core.composer_history` (tests/composer.cmake:33) and
`test_prompt_history_sqlite` (tests/composer.cmake:46) and `test_prompt_history_panel` (tests/composer.cmake:49, whose
search now uses the wider rule) must still pass unchanged
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core
**Performance Goals**: preview and erase over 5000 entries each under 2 s on MemoryWorkspaceStore (SC-005)
**Constraints**: Qt-free and network-free; erase is all-or-nothing in one write transaction; nothing but history
entries changes; excerpts are returned to the caller only, never logged
**Scale/Scope**: about 120 lines in prompt_history.cpp, one test program

## Constitution Check

- II Offline core: no provider, no network. PASS
- VII Privacy: erases the person's words; the notice names copies that may remain (MG-450 wording kept). PASS
- Studio 2.0: person-only erase, refusal on read-only, no song record changes. PASS
- V Verification: one check with the ASCII-only plant; MG-450 tests as regression. PASS
- Old route: no stored field added; older workspaces are searched and erased with the same rules. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1298-mg-1298-privacy-provider-proposal-review-musician-measure/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/history-erase.md
└── checklists/requirements.md, checklists/history-erase.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/prompt_history.h   # ErasePreview, previewPromptErase, eraseMatchingPrompts; promptMatches rule text
src/composer/prompt_history.cpp                 # promptMatches -> text::containsFolded; the two new functions
tests/core_standalone/history_erase_check.cpp   # backlog.cap_0012.ac01_history_erase_beyond_ascii (with the plant)
tests/privacy_provider.cmake                    # registration
```

**Structure Decision**: extend the MG-450 module; no new module, no store change.

**Shared with**: MG-1328 owns include/midigenesis/core/text_fold.h, src/core/text_fold.cpp and `core.text_fold`; this
feature only calls `containsFolded` (if MG-1328 has not landed when this is implemented, the implementing agent adds
text_fold exactly per specs/1328-.../contracts/payload-report.md and MG-1328 then reuses it). MG-1297 and MG-1299 share
the "proposal review" area but touch src/orchestration/revision_request.cpp, not the prompt history: no shared file.

## Splits

- GUI split (studio window slot, new id needed): the history panel (src/gui/prompt_history_panel.cpp) gains an "Erase
  all matches..." action that shows the preview list and the notice and calls `eraseMatchingPrompts` with the preview's
  fingerprint.

## Complexity Tracking

None.
