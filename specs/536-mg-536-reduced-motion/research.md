# Research: MG-536 Reduced motion

## Decision 1: default from Windows

- Decision: without a studio preference, reduced motion follows "Show animations in Windows", read with
  `SystemParametersInfo(SPI_GETCLIENTAREAANIMATION)` (S713: "Determines whether animations are enabled or disabled";
  the page links the flag to seizure risk from flashing and moving content).
- Alternatives: Qt's motion preference hint (Qt 6.12+, S339) is not in the Qt 6.11 kit used here; a version-gated use
  can replace the Windows call later.

## Decision 2: what counts as non-essential motion

- Decision: all Qt widget effects (animated and faded menus and tooltips, combo and tool box animation) and dock
  animation. The studio has no other animation objects (object scan); follow paging is a jump and is a separate
  choice (WCAG 2.2.2 pause/stop/hide via A11Y-09).

## Decision 3: persistence

- Decision: write at the moment of change; Save layout continues to write the same key (compatibility with
  MG-309/MG-395 layout restore).

## Sources

- S713 Microsoft, SystemParametersInfoW function (SPI_GETCLIENTAREAANIMATION, Accessibility parameters).
- S339 Qt QStyleHints / QAccessibilityHints (MG-308), S335 WCAG 2.3.3 and 2.2.2 (MG-308).
