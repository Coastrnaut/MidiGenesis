# Implementation Plan: MG-536 Reduced motion

**Branch**: worktree branch (spec dir `536-mg-536-reduced-motion`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Coordination**: new file `src/gui/motion_prefs.{h,cpp}`; small hooks in `mainwindow.{h,cpp}` (existing
`setReducedMotion`, View menu). No timeline, contrast or DPI files (MG-531..534 agent) are edited; the shell's
shared playhead and the layered roll are driven through their existing public setters.

## Summary

1. **`motion_prefs.h/.cpp`** (GUI):
   - `systemAnimationsEnabled()`: Windows `SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION)` (read only; true when
     the call fails or off Windows); `setSystemAnimationsForTest(std::optional<bool>)`.
   - `kMotionEffects`: UI_AnimateMenu, UI_FadeMenu, UI_AnimateCombo, UI_AnimateTooltip, UI_FadeTooltip,
     UI_AnimateToolBox (6, `static_assert` on the count); `applyMotion(QMainWindow*, bool reduce)` sets all of them and
     `setAnimated(!reduce)`; `enabledMotionEffects()` lists those still on.
   - `MotionPreferences(settingsFile)`: `reduceMotion()` = stored value or `!systemAnimationsEnabled()`;
     `setReduceMotion(bool)` and `setFollowPlayhead(bool)` store at once (`ui/reducedMotion`, `ui/followPlayhead`).
   - `applyFollow(QMainWindow*, bool)`: Studio 2.0 shell shared playhead `setFollow`, every `LayeredRollWidget`'s
     `followController().setEnabled`.
   - `animationFindings(QWidget* root)`: animation objects (`QAbstractAnimation` children), indeterminate
     `QProgressBar`s, `QMovie`s; "objectName: reason".
2. **MainWindow**: constructor loads both preferences and applies them; `setReducedMotion` applies through
   `applyMotion` and stores at once; new checkable `actionFollowPlayhead` (View > &Follow playhead) with
   `setFollowPlayhead(bool)` / `followPlayhead()`; `restoreLayout` keeps working (reads the same key).
3. **Docs**: keyboard.md row (Alt+V, F), capability map row, research note, source S713 (SPI_GETCLIENTAREAANIMATION).

## Technical Context

C++20, MSVC /W4 /WX, Qt 6 Widgets; user32 (`SystemParametersInfoW`) in GUI code only. Test `test_reduced_motion`
(RUN_SERIAL: starts studio windows). Core untouched.

## Constitution Check

II pass (GUI only, read-only system query, no network). V: red phase logged. VI: object scan and flags only; no
claim about how motion feels to a person. Post-design: unchanged.

## Test design

- System default: test value "animations off" → new window reduced, `enabledMotionEffects()` empty, not animated.
- Toggle via action → new window keeps it without Save layout; turning it off re-enables all 6 effects.
- Follow: studio2 window, action off → shell playhead `follow()` false, every layered roll follow disabled; new window
  starts off; on again restores both.
- `animationFindings()` empty for classic and studio2 windows; planted `QPropertyAnimation` and indeterminate
  progress bar detected.
