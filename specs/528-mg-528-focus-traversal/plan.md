# Implementation Plan: MG-528 Focus traversal

**Branch**: worktree branch (spec dir `528-mg-528-focus-traversal`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: The predecessor MG-527 is done in this branch. MG-512..MG-526 are pending, and the lead moved this feature ahead. A concurrent agent owns the playback, instrument preview and mixer files. The changes here are limited to `src/gui/focus_traversal.*`, `src/gui/editors.*` (the focus outline), `src/gui/panels.cpp` (Tab keys in the two dialogs), `src/gui/keymap.cpp` (the reserved-key exception), and the `src/gui/mainwindow.*` wiring: the View menu entries, one virtual override and the installation call.

## Summary

A `FocusNavigator` (GUI layer) computes the window's focus regions live from the dock layout: left docks, then the central timeline and piano roll, then the right docks, then the bottom docks. Only regions that are visible, not floating and in front are included. It reorders Tab and Shift+Tab by region, so `MainWindow::focusNextPrevChild` delegates to it. It provides F6 and Shift+F6 region jumps, which become View menu commands in the MG-527 action map. It also normalizes Tab handling: text areas move focus instead of inserting tabs, and item views leave on Tab. Normalization runs for existing widgets and for widgets polished later, because the track panel and other panels rebuild their children. The timeline and piano roll paint a 2 px highlight-colour focus outline.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6.11 Widgets. Only Qt 6.5+ APIs are used.
**Dependencies**: mg_gui
**Storage**: none. The order is computed live.
**Testing**: `tests/gui/test_focus_traversal.cpp` (offscreen, RUN_SERIAL). The window and dialog trap scan, the Tab-cycle region order, F6 and Shift+F6, the focus-outline renders, no dialogs on focus movement, and the doc table compared with the live regions. Regression: `test_keyboard_action_map`, `test_studio` and every GUI suite.
**Constraints**: no change to mg_core or playback. The navigator never creates widgets or opens windows.

## Constitution Check

- I/II: GUI layer only, no network. Pass.
- V: a red-phase build before `focus_traversal.h` exists. Planned.
- VI: automated focus paths are labelled automation. The Narrator review stays with MG-540. Pass.

The post-design re-check is unchanged and passes.

## Design

```cpp
namespace mg::gui {
struct FocusRegion { QString id; QWidget* root; };          // id: dock objectName or "timeline"/"pianoRoll"
class FocusNavigator : public QObject {
public:
    explicit FocusNavigator(QMainWindow* window);            // installs the polish filter and normalizes existing widgets
    QList<FocusRegion> regions() const;                      // live, ordered, visible only
    QList<QWidget*> tabSequence() const;                     // focus targets in region order (proxies resolved, deduplicated)
    bool focusNextPrev(bool next);                           // Tab/Shift+Tab; false when focus is outside the sequence
    bool focusRegion(int delta);                             // F6 (+1) / Shift+F6 (-1); wraps
    QString regionOf(const QWidget*) const;
    static void normalizeTabKeys(QWidget* root);             // QPlainTextEdit/QTextEdit tabChangesFocus, item views no tab navigation
protected:
    bool eventFilter(QObject*, QEvent*) override;            // QEvent::Polish for widgets owned by the window or its dialogs
};
}
```

The MainWindow wiring is `focusNextPrevChild(bool)` returning `nav_->focusNextPrev(next) || QMainWindow::focusNextPrevChild(next)`, plus View > "Ne&xt panel" (F6, `actionNextPanel`) and "Pre&vious panel" (Shift+F6, `actionPreviousPanel`). For the MG-527 map, a reserved key may be re-assigned to the command whose default it is, so the F6 commands can be restored after they are cleared.

## Test oracle

- Trap scan: for each control in `tabSequence()`, raising every tabbed dock in turn, Tab and then Shift+Tab each change `QApplication::focusWidget()`. Dialogs (wizard, extensions, shortcuts) each have their own scan.
- Region order: one cycle of Tab presses from the first Tracks control. The compressed region list equals `[dockTracks, timeline, pianoRoll, dockChords, dockLibrary, dockJobs]`, and the cycle returns to the start.
- F6: six presses visit those regions and wrap. Shift+F6 visits them in reverse.
- Outline: `grab()` of each canvas, focused and unfocused. The 2 px border pixels differ and match the highlight colour.
- No context change: during the scans, no new top-level visible window appears and the player is not playing.
