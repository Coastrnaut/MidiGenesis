# Implementation Plan: MG-534 DPI scaling

**Branch**: worktree branch (spec dir `534-mg-534-dpi-scaling`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Divergence**: `src/pianoroll` and `src/gui/pianoroll*` belong to the concurrent MG-530 work and are not edited or
probed here (the layered roll is not in the default layout).

## Summary

1. **Scan helper** (GUI layer, reusable by MG-535): `src/gui/clip_scan.h/.cpp`:
   - `struct ClipFinding { QString path; QSize actual, needed; QString reason; }`.
   - `QList<ClipFinding> clipFindings(QWidget* root)`: every visible, non-zero-sized QAbstractButton, QComboBox,
     QLineEdit, QAbstractSpinBox, QTabBar, QLabel (with text, no word wrap, not elided) and QMenuBar under `root`:
     `reason = "below minimum size"` when `width < minimumSizeHint().width()` or `height < minimumSizeHint().height()`
     (QLabel: `width < fontMetrics().horizontalAdvance(text)`; tab bars per tab rect vs tab size hint). Widgets inside
     a scroll area's viewport are skipped (they can scroll). Path = objectName chain like MG-529.
2. **Fixes** for findings in editable files (e.g. fixed pixel widths that ignore the font).
3. **Tests** `tests/gui/test_dpi_scaling.cpp` registered four times (`test_dpi_scaling_100/125/150/200`) with
   `QT_SCALE_FACTOR` = 1, 1.25, 1.5, 2 and `QT_ENABLE_HIGHDPI_SCALING=1` (RUN_SERIAL):
   - `scaleIsApplied`: `devicePixelRatio()` of the window equals the requested factor (read from the environment).
   - `noClippedControls`: MainWindow at 1280x800 logical, shown; for each dock tab group raise each panel in turn;
     `clipFindings(&w)` empty (minus a matching exclusion table, expected empty); then application font x1.5 and the
     same check (window enlarged only if a size hint demands more than the screen; recorded).
   - `legacyRollHitTest`: a song with notes; for 3 notes click the centre of `notePos` + half cell: `selected()` is
     that note; `grab()` pixel at centre x dpr has the note colour (not the background).
   - `keyStripHitTest`: press at `yOfPitch(p) + rowHeight/2` auditions pitch p (KeyAuditioner pitch) for 3 pitches.
   - `timelineHitTest`: ArrangementTimelineView: marker click selects marker i; lane header click selects lane i;
     rendered pixel at a clip centre x dpr equals the clip fill colour.
4. **Docs**: `docs/round3/ux/dpi-scaling.md` (method, scales, findings and fixes, owner-pending real monitors);
   research note; sources S693 (Microsoft High DPI desktop development) and S694 (Microsoft text scaling), S428 and
   S424 reused.

## Technical Context

C++20 /W4 /WX, Qt 6 Widgets/Test, offscreen QPA with QT_SCALE_FACTOR. No core change, no network.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: GUI-only. |
| V Test-first | Planned: red-phase log of the first findings before fixes. |
| VI Honest claims | Pass: toolkit scaling on the offscreen platform; real monitors owner-pending. |
| VII Provenance | Pass: S693, S694; S428, S424 reused. |

Post-design re-check: pass.
