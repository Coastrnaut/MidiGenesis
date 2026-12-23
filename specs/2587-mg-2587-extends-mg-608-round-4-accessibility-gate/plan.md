# Implementation Plan: MG-2587 Round 4 accessibility additions

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

**AC-1 (product change).** src/gui/accessible_alerts.h/.cpp: move the announcement part of `AlertCenter::post` (accessible_alerts.cpp:28-37: `QAccessible::isActive()`, `QAccessibleAnnouncementEvent` with politeness on Qt 6.8+, `setAccessibleName` fallback) into a free function `announceTo(QWidget* source, const QString& text, AlertLevel level)`; `post` calls it (no behaviour change). src/gui/start_screen.cpp: `showAnnouncement(text)` (line 311) gains `AlertLevel level = AlertLevel::Polite` and calls `announceTo(announcement_, text, level)` after setting the text. The failed-connection branch (lines 243-251) and the post-accept connection failure (lines 259-264) pass `AlertLevel::Assertive`; `composeOffline` (lines 278-287) does not call `showAnnouncement`: it shows its text in the status bar and then closes the dialog through `reachComposing`, so it posts the same text with `w_->alertCenter()->post(AlertKind::Provider, text, AlertLevel::Polite)` right after `statusBar()->showMessage(text)` (the studio window is the visible host from then on). Focus handling is unchanged (`offline_->setFocus` as today). The recent-song hint (line 292) and the open failure (line 302) go through `showAnnouncement` and are polite by default. `announceTo` is synchronous, so nothing can be announced after the dialog closes (spec Edge Cases). A second identical failure is a second `showAnnouncement` call and is announced again (no repeat guard on this route).

**AC-2/AC-5 (test only).** New test file tests/gui/test_mg2587_a11y.cpp (globbed into mg_studio_tests). Slot `enterInNamedViews`: builds each of the five MAC-RUN-011 views as the product does (TrackPanel src/gui/editors.cpp:346, the agent findings table agent_findings_panel.cpp:70, the AI activity tree ai_activity_view.cpp:87, the MGL diagnostics list mgl_editor.cpp:235, the role task cards list role_task_cards_panel.cpp:74), each with one current row; sends Return and Keypad+Enter and counts `activated(QModelIndex)` on the view (1 each); opens a cell editor (`edit(currentIndex())`) where the view is editable and checks Return commits with 0 activations. Planted: the `DeafList` pattern of tests/gui/test_enter_key.cpp:153-168 (a view that swallows Enter) must fail the same helper.

**AC-3/AC-6 (test only).** Slot `comboNames`: three QComboBox cases in a QDialog (accessibleName "Key tonic" with current text "C"; buddy QLabel "&Tempo" only; neither) read by `spokenName` (src/gui/accessible_naming.h:31): "Key tonic", "Tempo", empty, and the scan `namingDefects(dialog)` (accessible_naming.h:45) lists only the third. Planted: the scan of a combo whose name is only its current text must not count as named.

**AC-4/AC-7 (test only).** Slot `dialogButtonsContrast`: reuses the rendered measurement of tests/gui/test_contrast_audit.cpp `renderedControlsReadableUnderEitherSystemScheme` (lines 152-205) for a QDialogButtonBox with OK, Cancel, Close in light, dark and high-contrast themes, requiring >= 4.5:1, and a planted palette with Cancel's text at 1.49:1 that must be reported. The measurement helper `renderedTextContrast` is moved from test_contrast_audit.cpp into a small shared test header tests/gui/contrast_probe.h (included by both); test_contrast_audit's behaviour is unchanged.

**AC-1 test.** Slot `startScreenAnnounces` in the same file: StartScreenDialog with a mock provider whose connection is refused (scripted refusal, no network), an accessibility update handler (`QAccessible::installUpdateHandler`) with `QAccessible::setActive(true)`; the failed connection raises one Assertive announcement whose text equals `startAnnouncement`'s text, with focus on the Compose offline choice; Compose offline raises one Polite announcement from the studio window with the status-bar text; a second identical failure raises a second Assertive announcement; with the handler inactive no announcement event. Planted: `showAnnouncement` without `announceTo` (MG-608 as passed) fails.

Registration in tests/qt/CMakeLists.txt beside backlog.mg_3525 (line 947): backlog.r8_314.ac01 (startScreenAnnounces), ac02 and ac05 (enterInNamedViews), ac03 and ac06 (comboNames), ac04 and ac07 (dialogButtonsContrast), each `COMMAND mg_studio_tests test_mg2587_a11y <slot>`, TIMEOUT 300, RESOURCE_LOCK qt-offscreen, offscreen ENVIRONMENT.

## Edit path and song kinds

None: no song edit; no lock or guard.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets
**Testing**: backlog.r8_314.ac01..ac07, plus test_accessible_alerts, test_start_screen, test_contrast_audit, backlog.mg_3525.ac02_enter_in_lists as regressions
**Constraints**: offline; mock provider only; offscreen
**Scale/Scope**: about 3 h

## Constitution Check

- Accessible alerts, no focus move: PASS
- No provider contact, mocks never counted as real: PASS
- Windows builds unchanged except AC-1's announcement (no platform branch added): PASS
Re-check after design: PASS.

## Project Structure

```text
src/gui/accessible_alerts.h/.cpp
src/gui/start_screen.h/.cpp
tests/gui/test_mg2587_a11y.cpp (new), tests/gui/contrast_probe.h (new), tests/gui/test_contrast_audit.cpp
tests/qt/CMakeLists.txt
```

## Complexity Tracking

None.
