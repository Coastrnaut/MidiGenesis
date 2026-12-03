# MG-536 Reduced motion: research note

Round 3 research note. Access date for the new source: 2026-12-01. Related: [keyboard.md](../ux/keyboard.md),
[accessibility.md](accessibility.md) (MG-308 checklist A11Y-09, A11Y-20), [specs/536](../../../../../../specs/536-mg-536-reduced-motion/spec.md).

## Scope and non-goals

Scope: non-essential widget animation, playhead following as a choice, persistence, and proof that no task feedback
depends on motion. Non-goals: live reaction to a Windows change while running, the projectM visualizer (own window and
setting), a person's review (MG-540).

## Sources

| ID | Source | Used for |
|---|---|---|
| S713 | Microsoft, SystemParametersInfoW, SPI_GETCLIENTAREAANIMATION | default from "Show animations in Windows"; the seizure-risk rationale |
| S339 | Qt QStyleHints / QAccessibilityHints (MG-308) | the Qt motion preference exists only from Qt 6.12; the kit is 6.11 |
| S335 | WCAG 2.2 (MG-308) | 2.3.3 animation from interactions, 2.2.2 pause, stop, hide |

## Decisions

- Without a stored choice, reduced motion follows "Show animations in Windows" (S713). The person's choice is stored
  at once (`ui/reducedMotion`) and then wins. Before, it was written only by Save layout and was never restored at
  start.
- Reduced motion turns off all 6 Qt widget effects (animated and faded menus, combo popups, animated and faded
  tooltips, tool boxes) and dock animation. Before, it turned off 3 effects.
- View > Follow playhead (`ui/followPlayhead`, default on) drives the Studio 2.0 shared playhead and every layered
  roll's follow. The roll's F key still toggles one view. Follow is independent of reduced motion, because its paging
  is a jump, not an animation.
- An object scan finds no animation object, no indeterminate busy indicator and no animated image in the classic or
  Studio 2.0 window. Feedback is text: status bar, labels and accessible names.

## Finding during implementation

The first object scan found 47 animation objects in the classic window, all with target `QDockWidget/geometry`. They
are the main window's dock-layout animators. They always exist, stay stopped, and run only while the window is
animated, which reduced motion turns off. The scan therefore reports running or paused animations, not every animation
object. A planted running animation and an indeterminate busy indicator are both reported.

A second finding: `QApplication::isEffectEnabled` is false for every effect while `UI_General` is off. Reduced motion
now switches `UI_General` together with the 6 effects.

## Limitations

- After a choice is stored, there is no menu entry to return to following Windows (clearing the setting does).
- The Windows value is read when a window starts.
- Flags and objects are checked. Nobody judged how motion feels.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Results come from automated tests only.
