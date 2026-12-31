# Implementation Plan: an over-long prompt typed in the new-song wizard comes back on reopening (MG-4932)

**Branch**: `fix/closeout-windows-2` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The wizard reads its kept draft with a second reader that keeps a text over its limit and reports it, instead of refusing the
whole draft. The strict readers stay as they are. A draft that can't be read is not written over until a field changes.

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: none new. **Storage**: the wizard's own setting `quickstart/draft`; its form is unchanged.
**Testing**: `core.composer_quickstart` (Qt-free), `test_quick_start_wizard` and `test_recovery_messages` (offscreen, settings in a temporary file).
**Target Platform**: Windows x64; the code has no platform branch.
**Performance Goals**: none; a 1 MiB text is read once when the wizard opens.
**Constraints**: `parseBrief` and `parseQuickStart` refuse the same texts with the same codes and messages as before.
**Scale/Scope**: 4 product files and 3 headers, 3 test files.

## Constitution Check

- Qt-free core: the reader is in mg_core, the window only calls it. PASS.
- Privacy and network: nothing is sent; the text stays in the per-user settings, where it already was. PASS.
- Earlier songs and drafts keep their bytes: no writer changes. PASS.
- Words for the person: none new. PASS. After the design: unchanged.

## Design

1. `src/composer/brief.cpp`: the body of `parseBrief` becomes one internal reader with an optional list of limit errors.
   Without the list it is `parseBrief`. With it, `parseKeptBrief(text, overLimit)` keeps a text over its byte limit and a list
   over its item count, adds the same error to the list and reads on. Wrong types, unknown fields, a wrong schema and invalid
   text are refused in both.
2. `src/composer/quickstart.cpp`: `parseKeptQuickStart(text, overLimit)` in the same way for the title and the folder, with
   `parseKeptBrief` for the brief. Both `Kept` readers use the general 64 MiB limit instead of 256 KiB.
3. `src/gui/quick_start_wizard.cpp`: `loadKeptDraft` calls `parseKeptQuickStart`. With a limit error it fills the fields and
   calls `showRefusal` with the catalogue's text of the first one. A missing provider is added after it.
4. `keepDraft` writes nothing while the draft could not be read and the form equals `openedText_`, the form's text at the end of
   the constructor.
5. `src/gui/brief_panel.cpp`: a description over the limit isn't searched for tempo, metre and reading words, and gets no notes about
   them. It has to be shortened first, and then it is read as before. Without this each key in a pasted 1 MiB text starts all readers.

Product caller: `QuickStartWizard::loadKeptDraft`, from the constructor (src/shell/studio_shell.cpp opens the wizard).

## Project Structure

```text
include/midigenesis/composer/brief.h, src/composer/brief.cpp             parseKeptBrief
include/midigenesis/composer/quickstart.h, src/composer/quickstart.cpp   parseKeptQuickStart
src/gui/quick_start_wizard.h, .cpp                                       restore and guard
src/gui/brief_panel.cpp                                                  no text readers over the limit
tests/core_standalone/composer_quickstart_check.cpp                      readers, strict and kept
tests/gui/test_quick_start_wizard.cpp                                    overLimitTextsComeBack, unreadDraftStays
tests/gui/test_recovery_messages.cpp                                     wizardKeptDraft: restored, same words
```

## Complexity Tracking

None.
