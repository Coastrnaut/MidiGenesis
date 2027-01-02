# Implementation Plan: MG-2278 Extends MG-020 Project persistence

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The behaviour exists (MG-1632: `recoveryOffer_` in src/gui/mainwindow.cpp ~763 returns Keep for No, Escape and close;
`checkRecovery()` ~1479 removes the journal only on a confirmed Discard; the song workspace question ~146-167 has
Escape = Open read-only). MG-2278 adds one acceptance test of record, `backlog.r8_005.ac01`, a new Qt Widgets test
`tests/gui/test_recovery_decline_keeps.cpp` that drives the real dialogs of both recovery screens from a timer (same
`Answerer` pattern as tests/gui/test_recovery_journal_kept.cpp) and compares bytes. The check itself is tried through the existing
seam `MainWindow::setRecoveryOfferDecider` with `JournalOffer::Discard`: the oracle must
see that the journal is gone. MG-020's passed behaviour is a planted patch outside the repository, not run (decision 484). No product change is expected; a decline path the test
finds writing is fixed in src/gui in this feature.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets · **Primary Dependencies**: mg_gui (MainWindow, StudioDocument) ·
**Storage**: recovery journal file (`recovery.mgj`), song workspace folder (database + session data) · **Testing**:
mg_studio_tests program, offscreen (QT_QPA_PLATFORM=offscreen), scratch QTemporaryDir · **Target Platform**: Windows,
Linux, macOS · **Project Type**: desktop app · **Performance Goals**: test under 60 s · **Constraints**: offline, no
provider, no new UI wording · **Scale/Scope**: ~1 h

## Constitution Check

- Offline/no provider: test only opens local scratch files. PASS
- Qt-free core: untouched (GUI only). PASS
- V (tests with planted faults): planted patch written, not run without the owner's yes (decision 484). PASS
- Studio 2.0 recovery rules ("do not automatically contact providers on reopen"): unchanged. PASS
Post-design: PASS.

## Project Structure

```text
tests/gui/test_recovery_decline_keeps.cpp   # new: classic No/Escape/close, workspace read-only/Escape/close, lost journal seen
tests/workspace_saving.cmake                # add_test(NAME backlog.r8_005.ac01 ...); the program itself is picked up by the tests/gui/test_*.cpp glob in tests/qt/CMakeLists.txt:440
src/gui/mainwindow.cpp                      # only if a decline path is found writing (expected: no change)
```

## Test plan

- Feature regex: `^backlog\.r8_005\.ac01$|^test_recovery_decline_keeps$`
- Regression: `test_recovery_journal_kept|test_studio_recovery|^backlog\.cap_0228\.`
- Planted patch, not run (decision 484): `MG-2278-a-decline-deletes.patch`; expected red: `classicDeclineKeeps`, `onlyConfirmedDiscardRemoves`.

## Splits

The whole feature is studio-window work (tests/gui, src/gui): schedule it on the studio window slot.

## Complexity Tracking

None.
