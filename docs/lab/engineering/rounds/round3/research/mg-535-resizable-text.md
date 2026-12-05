# MG-535 Resizable text: research note

Round 3 research note. Access date for the new source: 2026-12-01. Related: [keyboard.md](../ux/keyboard.md),
[accessibility.md](accessibility.md) (MG-308 checklist A11Y-19), [specs/535](../../../../../../specs/535-mg-535-resizable-text/spec.md).

## Scope and non-goals

Scope: the studio's text size follows the Windows text size (100 to 225 %) or a per-user studio choice, and the
prompt, the notices and the save status stay legible at every size. Non-goals: display scaling (MG-534), zooming the
piano roll or timeline drawings, live reaction to a Windows change while the studio runs, and a person's review at
200 % (MG-540).

## Sources

| ID | Source | Used for |
|---|---|---|
| S712 | Microsoft, Text scaling (Windows apps) | 100-225 % range; Win32 apps get only menus, icons and toolbars scaled; auto-sizing, wrapping, full text in a tooltip when clipped |
| S335, S336 | WCAG 2.2 and WCAG2ICT (MG-308) | 1.4.4 Resize text via A11Y-19 |

## Decisions

- The studio applies the text size itself, because Windows does not enlarge Qt Widgets text (S712, Support).
- Default: follow Windows. View > Text size offers "Follow Windows text size (N %)" and fixed 100, 125, 150, 175,
  200 and 225 %. The choice is stored at once in the per-user settings (`ui/textScale`). It is never song data. The
  menu has access keys only. No new shortcut is added, so the piano roll's Ctrl+= and Ctrl+- zoom keys are not shadowed.
- The prompt wraps at its width and keeps a minimum of 3 lines in the current font. The bar estimate wraps. The save
  status grows with its text. The status bar draws one line, so the full current notice is also its tooltip and its
  accessible description (S712, Use a tooltip).

## Limitations

- The Windows value is read from the per-user accessibility registry value. The page read does not document that
  location. A missing or out-of-range value falls back to 100 %.
- Widgets with their own fixed fonts (piano keyboard row labels) and fixed-height scrolling text views keep their size.
  They scroll and are not clipped.
- The checks measure font metrics on the offscreen platform. Nobody looked at the screen.

## Side effects recorded

- Naming the wizard prompt `wizardPrompt` changed its MG-302 inventory key from the placeholder-text form to
  `control:CompositionWizard/wizardPrompt`. The MG-303 task analysis, the MG-302 baseline review, the MG-314 usability
  baseline (JSON, Markdown and the `ux_baseline` replay tool) now use the new key. No measured value changed.
- The MG-302 inventory oracle (`mg_repo_check ux-inventory`) also reads the literal action names in
  `src/gui/text_scale.cpp`, because the Text size submenu is built there rather than through the window's `act()` helper.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Results come from automated tests only.
