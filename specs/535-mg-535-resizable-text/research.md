# Research: MG-535 Resizable text

## Decision 1: apply the Windows text size in the application

- Decision: read the per-user Windows text size and scale the application font; offer a studio override.
- Rationale: Microsoft states that text scaling reaches classic Win32 programs only for menus, icons and toolbars,
  and that apps with custom controls or older frameworks must handle it (S712, "Support"). Qt Widgets falls in that
  group.
- Alternatives: rely on DPI scaling (enlarges everything, owned by MG-534); per-panel zoom (not requested).

## Decision 2: reading the value

- Decision: the per-user accessibility registry value `TextScaleFactor` (100..225), read only, via QSettings.
- Rationale: available without WinRT; the range matches S712 ("100% ... up to 225%"). The UISettings
  TextScaleFactorChanged event (S712, "Support text scaling natively") would need WinRT; live updates are a non-goal.
- Limitation: the registry location is not documented on the page read; a missing or out-of-range value falls back
  to 100 %.

## Decision 3: wrapping and auto-sizing

- Decision: no fixed heights on the acceptance texts; the prompt keeps a font-relative minimum of 3 lines and wraps
  at the widget width; the bar estimate label wraps; long status notices are exposed in full as tooltip and
  accessible description (the status bar draws one line).
- Rationale: S712 "Use auto-sizing", "Use text wrapping", and "Use a tooltip" when text is clipped.

## Sources

- S712 Microsoft, Text scaling (Windows apps), sections Overview, Support, UX guidance.
- S335/S336 WCAG 1.4.4 via MG-308 A11Y-19.
