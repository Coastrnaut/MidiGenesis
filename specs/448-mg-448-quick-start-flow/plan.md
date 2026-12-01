# Implementation Plan: MG-448 Quick-start flow

**Branch**: `448-mg-448-quick-start-flow` (worktree branch `worktree-agent-a7f26377967751399`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/composer/quickstart.h` / `src/composer/quickstart.cpp` (module `composer`): the versioned
pre-creation draft `mg.composer.quickstart/1` (title, MG-447 brief, provider profile reference, parent folder, plan-now
flag), `proposeFolderName()` (Windows naming rules, S801), `checkLocation()` (pure string analysis plus caller-supplied
existence facts: absolute path, length, reserved names, occupied target; warnings for UNC network shares and
synchronised folders, S368), `providerOptions()` over the MG-483 registry (offline first, default), `resolveProvider()`
(missing profile reported, never substituted), the per-song provider choice record `mg.composer.provider/1` under draft
key `composer.provider`, the step machine `QuickStartFlow` (Brief -> Provider -> Location -> Review; Next validates the
step; Create allowed only on Review) and `storeNewSongDrafts()` (brief + provider choice in ONE checkpoint through a
caller-supplied bundle saver). The Qt `QuickStartWizard` dialog (`src/gui/quick_start_wizard.*`) hosts the steps (the
MG-447 `BriefPanel` without its Plan button on the brief step), keeps the draft in per-user `QSettings` group
`quickstart/` on Next/Cancel/close, creates the workspace only on Create song through
`StudioDocument::attachWorkspace(dir, title)`, stores both drafts in one stage checkpoint, then (plan-now) obtains an
MG-447 ticket and emits `planRequested(ticket)`; success clears the kept draft.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.

**Primary Dependencies**: MG-447 brief and `saveForDispatch`; MG-483 `ProviderProfileRegistry`, `ProfileReference`,
`referenceToJson`/`referenceFromJson`, `describeMissingProfile`; `mg::qt::loadProviderProfiles(QSettings&)`;
`StudioDocument::attachWorkspace/saveDraft/setDraftDirty`; MG-325 project lock (via attach).

**Storage**: no schema change. After creation: workspace folder with `workspace.sqlite`; drafts `composer.brief` and
`composer.provider` in the first manual/stage checkpoint. Before creation: `QSettings` key `quickstart/draft` (JSON
text, no secrets).

**Testing**: `core.composer_quickstart` (Qt-free): draft round trip and refusals; folder-name table (reserved
characters, device names CON/NUL/COM1/LPT9 with and without extension, trailing dots/spaces, empty, 80-char cap,
Unicode kept); location table (relative, drive-relative `C:x`, UNC warning, OneDrive/Dropbox/Google Drive/iCloudDrive/Box
warnings, 240-byte cap, occupied and existing-workspace refusals); provider options equal registry with offline first;
missing reference refused with the MG-483 message; step machine table (Next refusals per step, Back, Create only on
Review, cancel from every step changes nothing stored); storeNewSongDrafts on the in-memory workspace writes one
checkpoint holding both keys, a failing saver returns an error and the caller's generation callback is never run.
`test_quick_start_wizard` (Qt, offscreen, QSettings in a temporary INI file, QTemporaryDir parent): accessible names;
defaults (offline selected, plan-now on); cancel on each step creates no folder and the reopened wizard shows the
same values; Create song: the planRequested slot finds the folder, `workspace.sqlite`, both drafts and a ticket whose
hash matches the stored brief; zero transport-counter change; cancel after creation (planning refused by an invalid
brief later edited is not possible, so the test cancels at the plan step by a host returning busy) leaves the folder
and the brief; occupied folder refused with nothing written in it; success clears the kept draft.

**Target Platform**: Windows x64. **Project Type**: core module + Qt dialog.

**Constraints**: no network, no provider contact, no consent dialog in the wizard; the folder is created only on
Create song; nothing is ever deleted.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass. |
| II Qt-free offline core | Pass: path and provider logic are pure functions in mg_core. |
| III Modular | Pass: reuses workspace attach, drafts, profile registry, MG-447 brief. |
| IV MIDI correctness | N/A. |
| V Test-first | Pass: red phase first. |
| VI Honest quality | Pass: no usability claim from automation. |
| VII Privacy | Pass: profile references only; per-user local draft; S801/S368 registered or reused. |
| Studio 2.0 | Pass: workspace persisted before generation; offline default; no silent fallback; no auto network. |

Post-design re-check: pass.

## Project Structure

```text
specs/448-mg-448-quick-start-flow/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/quickstart.md
include/midigenesis/composer/quickstart.h, src/composer/quickstart.cpp
src/gui/quick_start_wizard.{h,cpp}; src/gui/brief_panel.{h,cpp} (setPlanActionVisible)
tests/core_standalone/composer_quickstart_check.cpp, tests/composer.cmake, tests/gui/test_quick_start_wizard.cpp
docs/round3/research/mg-448-quick-start-flow.md, source S801
```

## Thread and transaction boundaries

UI thread. Creation: attachWorkspace (lock + open + create transactions inside the existing service), then one stage
checkpoint transaction for both drafts, then the MG-447 checkpoint for the ticket (the brief is unchanged, so the
re-read matches), then the signal. No transaction is open while the signal runs.

## Complexity Tracking

No violations.
