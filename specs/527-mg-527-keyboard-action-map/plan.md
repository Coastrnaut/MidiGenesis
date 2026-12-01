# Implementation Plan: MG-527 Keyboard action map

**Branch**: worktree branch (spec dir `527-mg-527-keyboard-action-map`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: MG-526 and the playback phase MG-512..MG-526 are pending. The lead moved MG-527..MG-529 ahead because they apply to the current studio window and carry into the new shell. A concurrent agent owns `src/qt/playback*`, `src/gui/instrument_preview*` and a new transport service; this feature changes only menu text, shortcut and menu wiring in `src/gui/mainwindow.cpp` and does not touch those files.

## Summary

A GUI-layer keyboard action map (`src/gui/keymap.h/.cpp`) that discovers every keyboard binding of the studio window (menu commands in window scope, panel-local shortcuts in panel scope), computes access-key paths and conflicts of four kinds, applies and persists user overrides (refusing conflicts and reserved keys), plus a `KeyboardShortcutsDialog` (Tools > Keyboard shortcuts). MainWindow fixes the known conflicts (Transport to Alt+N, Generators export to Alt+X), gives every menu command an access key, adds View > Panels with 12 reopen commands, adds Ctrl+Q to Quit, and lets the track list activate a track with Enter.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6.11 Widgets (baseline Qt 6.5+ APIs only)
**Primary Dependencies**: mg_gui (Qt Widgets); no new library
**Storage**: per-user studio settings file (QSettings INI, group `keymap/`); no workspace/song data
**Testing**: `tests/gui/test_keyboard_action_map.cpp` (QtTest, offscreen, RUN_SERIAL because it builds the studio window); existing `test_studio`, `test_generator_browser`; `ux.inventory_drift`, `ux.capability_map`
**Target Platform**: Windows x64
**Performance Goals**: conflict analysis over < 100 bindings is immediate (< 10 ms); not separately measured
**Constraints**: mg_core untouched (Qt-free); no network; no change to playback logic
**Scale/Scope**: ~40 bindings, 7 menus + 1 submenu, 14 panels

## Constitution Check

- I (native toolchain): MSVC/CMake/Qt Widgets only. Pass.
- II (offline, Qt-free core): code only in `src/gui`; no network objects. Pass.
- V (test-first): red-phase build of the new test before `keymap.h` exists. Planned.
- VI (honest claims): automated keyboard paths are not user research; piano-roll note editing by keyboard is declared an exception owned by MG-530. Pass.
- Studio 2.0 ("keyboard paths"): satisfied for commands and panels. Pass.

Post-design re-check: unchanged, pass.

## Design

```cpp
namespace mg::gui {
struct KeyBinding {
    QString id;          // action objectName, or "<dock>/<name>" for panel shortcuts
    QString label;       // menu text without '&'
    QString scope;       // "window" or "panel:<dockObjectName>"
    QKeySequence defaultKey, key;
    bool critical = false;
    QString accessPath;  // "Alt+V, P, T" or empty
    QPointer<QObject> target;  // QAction or QShortcut
};
enum class ConflictKind { DuplicateKey, ShadowsMenuAccessKey, DuplicateMenuBarAccessKey, DuplicateMenuAccessKey };
struct AccessKey { QString scope; QString id; QString key; };  // scope "menubar" or menu title path
struct KeyConflict { ConflictKind kind; QString key; QStringList ids; QString reason; };
QList<KeyConflict> findConflicts(const QList<KeyBinding>&, const QList<AccessKey>&);
bool scopesOverlap(const QString& a, const QString& b);
bool isReservedKey(const QKeySequence&);
QString conflictKindName(ConflictKind);

class KeyActionMap : public QObject {
public:
    explicit KeyActionMap(QMainWindow* window);    // discovers menus, QActions and dock QShortcuts
    const QList<KeyBinding>& bindings() const;
    const QList<AccessKey>& accessKeys() const;
    const KeyBinding* find(const QString& id) const;
    QList<KeyConflict> conflicts() const;
    QStringList unreachableCritical() const;        // critical with no key and no access path
    QString keyboardPath(const QString& id) const;  // key text, else access path
    struct Outcome { bool ok = false; QString reason; };
    Outcome assign(const QString& id, const QKeySequence& key);   // refuses unknown, reserved, conflicting
    Outcome clear(const QString& id);
    void resetAll();
    QStringList load(QSettings&);                   // returns skipped ids with reasons
    void save(QSettings&) const;                    // overrides only, PortableText
signals: void bindingsChanged();
};
class KeyboardShortcutsDialog : public QDialog { ... table + QKeySequenceEdit + Assign/Clear/Reset all/Close + status label };
}
```

Panel shortcuts carry their stable id in a dynamic property `mgKeyId` (`generators.preview`, ...), so they need no object name. MainWindow owns the map (`keyActionMap()`), loads overrides after `buildMenus()`, saves on every change, and shows skipped entries in the status bar.

## Project Structure

```text
src/gui/keymap.h, keymap.cpp        new: map, analysis, dialog
src/gui/mainwindow.cpp/.h           access keys, View > Panels, Tools > Keyboard shortcuts, Ctrl+Q, map ownership
src/gui/generator_browser.cpp       Alt+E -> Alt+X, mgKeyId properties
src/gui/editors.cpp                 TrackPanel: Enter (activated) selects the track
tests/gui/test_keyboard_action_map.cpp
tests/CMakeLists.txt                RUN_SERIAL for the new test
tests/tools/ux_inventory.cpp, scripts/ux_inventory.py  submenu-aware oracle and dock mapping
docs/round3/ux/keyboard.md          reference table (checked by the test)
docs/round3/ux/inventory.*, capability-map.md, baseline-review.md  regenerated/updated
```

## Test oracle

- Unit (synthetic bindings): each conflict kind detected; different panels not a conflict; reserved keys; refusal leaves bindings unchanged.
- Window: zero conflicts; every critical command reachable; drive View > Panels > <key> for all 12 new commands after closing each dock (dock visible, focus inside); Alt-path execution for representative commands with QTest key clicks; overrides persist across two windows with one settings file; corrupt INI entries skipped; doc table equals live defaults.
- Negative: Ctrl+S on Stop refused naming Save; Tab refused; Alt+F refused (shadows File); unknown id refused.
