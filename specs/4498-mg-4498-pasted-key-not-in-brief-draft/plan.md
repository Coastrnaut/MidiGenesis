# Implementation Plan: A pasted API key is never stored in a brief draft

**Branch**: `feat/mg-4498-no-key-in-drafts` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4498-mg-4498-pasted-key-not-in-brief-draft/spec.md`

## Summary

The brief panel asks the core whether a brief holds key-like text before it hands the brief to the checkpoint. If it does, nothing is handed over and the panel says so. The New song window asks the same question about its title, location and brief before it writes its own draft to the program's settings (added on 2026-12-25).

## Technical Context

**Language/Version**: C++20, Qt 6 (window part)

**Primary Dependencies**: none new

**Storage**: the draft `composer.brief` of a song and the settings value `quickstart/draft`; both formats are unchanged

**Testing**: CTest; window test offscreen on a real song folder, with made-up key text

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop studio and Qt-free core

**Performance Goals**: none; the check reads at most the text that was just typed

**Constraints**: no request text and no stored format changes; a small change in the panel, because two other branches edit the same file

**Scale/Scope**: 4 source files with their headers, 3 test files, 1 page

## Constitution Check

- I, II: the rule sits in the Qt-free core; nothing new to install. Pass.
- III: nothing is sent; a credential stays out of the song. Pass.
- IV: no change to the music. Pass.
- V: each requirement has a test with a planted fault. Pass.
- VI, VII: old drafts stay readable. Pass.

After the design: no change, no violation.

## Design

- `composer::briefHoldsKey(const SongBrief&)` uses the one rule `mg::looksLikeKey` (include/midigenesis/core/key_text.h, ruling 371, header only) on the description, genre, mood, lyrics, instruments and constraints. It doesn't go through `briefIssues`, which stops at the first
  problem of a field, for example the size (FR-001).
- `BriefPanel::edited` returns before `setDraftDirty` when it is true (FR-001, FR-002, FR-004). The next change without key-like text goes the usual way (FR-005).
- `BriefPanel::updateIssues` adds the existing line "The brief cannot be kept: %1" with the existing refusal of that text (`composer::briefKeyIssue`). It is computed at each change, so it goes by itself, and it isn't
  counted as an issue (FR-003).
- `composer::quickStartHoldsKey(const QuickStartDraft&)` asks the same rule about the title, the location and the brief. `QuickStartWizard::keepDraft`, the only writer of the settings value, returns before it writes when it is true. So Next,
  Back, Create, Cancel, Esc and closing need no check of their own (FR-007).
- A label `quickStartKeyNote` stands above the status line on every page. It is shown for as long as the rule is true and doesn't repeat the text. It follows the signals of the title and the location and a new signal `BriefPanel::briefEdited`
  (FR-007).
- `QuickStartWizard::loadKeptDraft` asks before it fills the fields. If the draft holds a key, it writes the draft again with "[secret]" in its place and syncs; the fields show the same. Then it reads the value again; when it isn't the cleaned one, when the
  settings report an error, or when `mg::qt::damagedFileBehind` names a damaged file behind a temporary copy, the status line says "The key could not be removed: %1" (the sentence of the AI settings page) with the place of the settings (FR-011). A text that can't be parsed goes through `composer::unreadableDraftWithoutKeys`, which reads an escape such as `\n` before the key as a space (FR-008).
- `QuickStartFlow::next` refuses a title with a key under the new code `composer.quickstart.title_key` and a location with one under `composer.quickstart.location_key`; `createSong` asks once more before it makes the folder (FR-009).
- `briefIssues` applies the rule to the lyrics before they are read as lyrics, because that message can repeat a word (FR-010).
- src/orchestration/candidates/candidate_annotations.cpp had a copy of the older rule; it uses the shared one now (FR-013).

## Project Structure

### Documentation (this feature)

```text
specs/4498-mg-4498-pasted-key-not-in-brief-draft/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/requirements.md, checklists/privacy.md
```

### Source Code (repository root)

```text
include/midigenesis/core/key_text.h
include/midigenesis/composer/brief.h, src/composer/brief.cpp
include/midigenesis/qt/usersettings.h, src/qt/usersettings.cpp
src/orchestration/candidates/candidate_annotations.cpp
include/midigenesis/composer/quickstart.h, src/composer/quickstart.cpp
src/gui/brief_panel.h, src/gui/brief_panel.cpp
src/gui/quick_start_wizard.h, src/gui/quick_start_wizard.cpp
tests/gui/test_brief_panel.cpp, tests/gui/test_quick_start_wizard.cpp
tests/core_standalone/composer_quickstart_check.cpp
docs/guides/privacy-security.md
```

**Structure Decision**: existing files only.

## Public pages

`docs/guides/privacy-security.md` lists in two tables what the song's folder holds. Both rows get a remark that a brief with something that looks like an API key is not kept until it is removed (FR-006); it is on the branch with the new sentences. The sentence "Keys are never written to projects, exports, archives, logs or settings" needs no change; for a key pasted into the New song window it becomes true with FR-007 and FR-008.

The feature uses these sentences of the program: "The brief cannot be kept: %1", "The %1 contains something that looks like an access key; remove it." (now also for title, location and genre), "One of the %1 looks like an access key; remove it." (now also for lyrics), "Nothing was created.", "The kept new-song draft could not be read (%1); starting empty." and "The key could not be removed: %1".

No existing sentence says that an old key was removed from the settings. New sentences and the guide are one commit on the branch `feat/mg-4498-wording` and wait for the owner (FR-012).

## Complexity Tracking

No violation.
