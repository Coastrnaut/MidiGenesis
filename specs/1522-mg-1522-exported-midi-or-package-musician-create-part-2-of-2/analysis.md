# Analysis: Guided export with the keyboard alone (MG-1522), 2026-12-22 (redo)

Read: spec.md (US1, US2, FR-001..005, SC-001..003, edge cases), plan.md, tasks.md (T001-T005, all ticked), the test
tests/gui/test_export_dialog_keyboard.cpp and its registration. Constitution: Qt stays out of mg_core (test is on
mg_studio_tests); offline; no product change.

## FR / SC / AC table

| Item | Met by | Gap |
|------|--------|-----|
| FR-001 Tab reaches every focusable control, in a cycle | test_export_dialog_keyboard.cpp:67-72 (14 stops), :74-90 (walk, "unreachable: <name>", "no cycle"), :114 | none |
| FR-002 keys only: type folder, Alt+E writes the .mid | :110-123 (keyClicks into exportFolder, keyClick Alt+E on the window, file `<folder>/<name>/<name>.mid`) | none |
| FR-003 naming scan reports no unnamed control | :137-138 (`namingDefects(dlg)` empty) | none |
| FR-004 two planted contrasts named by object name | :140-146 (exportExcludeMuted text and name cleared, reported), :148-151 (exportBrowse NoFocus, `unreachable: exportBrowse`) | none |
| FR-005 dialog changes only on a defect; bytes unchanged | `git diff origin/main -- src/gui/export_assistant_dialog.cpp` is empty; tasks.md notes T005 | none |
| SC-001 14 of 14 stops reached | :67-72 lists 14, :114 requires no problem | none |
| SC-002 keys-only export writes 1 song .mid | :122 | LOW: the other default files are not counted; the SC's "(plus ...)" is informative only |
| SC-003 0 defects; both contrasts reported | :138, :146, :151 | none |
| US1/AC1 Tab cycle over the named controls | :67-72 (seven boxes, folder, Browse, name, two lists, Export, Close) | none |
| US1/AC2 Alt+E writes the file, status "Exported " | :120-123 | none |
| US2/AC1 scan 0 unnamed | :138 | none |
| US2/AC2 control without name reported | :140-146 | none |
| US2/AC3 control out of Tab order reported | :148-151 | none |
| Edge: Export disabled until a folder is given | :110-112 (folder typed before the walk) | none |
| Edge: song with sections (clips box enabled) | :53-58 | none |

Registration: tests/qt/CMakeLists.txt:484-485 `backlog.cap_0173.ac01_export_dialog_keyboard_only` (offscreen, TIMEOUT 300).

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | LOW | spec SC-002 | the files of the default answers besides the .mid are not counted | none needed; the SC names them in brackets only |

Coverage: 5/5 FR, 3/3 SC, 5/5 AC have a test line. 0 critical, 0 high. Tasks 5/5 map to US1/US2/polish.
