# MG-308 Accessibility research: native desktop checklist for Qt Widgets on Windows

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`python -I scripts/round3_research_check.py --feature MG-308` (CTest `research.round3_mg308`).

## Scope and non-goals

Scope: keyboard operation, focus, contrast, colour redundancy, screen-reader exposure, status announcements, target
size, motion and Windows high contrast for MidiGenesis Studio 2.0 (Qt 6 Widgets, Windows x64), with special attention
to the custom-painted piano roll and timeline. The checklist gives measurable design targets and the Qt mechanism and
test for each; owning features are MG-527..MG-541 plus the UI features that must comply.

Non-goals: no claim of WCAG conformance; no code change in this feature; no Narrator, Accessibility Insights or
contrast-theme review was performed here (those are manual checks for MG-540); no participant study.

## Sources

| ID | Source | Verification | Used for |
|---|---|---|---|
| S335 | W3C WCAG 2.2 Recommendation (12 December 2024) | full text | success criteria, thresholds, luminance and contrast formulas |
| S336 | W3C WCAG2ICT Group Note (11 December 2025) | official page (text for 1.4.3 and 2.4.13 not read) | applying WCAG to non-web software; CSS pixel to platform unit |
| S337 | Qt 6 Accessibility for QWidget Applications | official page | QAccessibleInterface, child elements, events, factories |
| S338 | Qt 6 Accessibility overview | official page | system palette and fonts, keyboard, no colour-only cues |
| S339 | Qt 6 QStyleHints and QAccessibilityHints | official page | colour scheme, contrast and motion preferences (Qt 6.10/6.12) |
| S340 | Microsoft UI Automation Overview | official page | providers, Name, ControlType, control patterns, events |
| S341 | Microsoft Complete guide to Narrator (Appendix B, scan mode) | official page | Narrator commands for the manual smoke script |
| S342 | Microsoft High contrast parameter (SPI_GETHIGHCONTRAST) | official page | detecting high contrast and using system colour pairs |
| S343 | Microsoft Contrast themes | official page | four built-in themes, system colour pairs, testing guidance |
| S344 | Accessibility Insights for Windows overview | official page | manual inspection and automated FastPass rule checks |

## Method

WCAG 2.2 success criteria (S335) were read through WCAG2ICT (S336): "web page" is read as the software program, and
CSS pixels are mapped to Windows effective (device-independent) pixels at 100% scaling, scaling with the display
factor. Each relevant criterion and platform requirement was turned into a measurable criterion and mapped to the Qt
mechanism (S337-S339) and the Windows interfaces (S340-S343). Tests marked `Automated:` are to be implemented by the
owning feature as Qt tests; tests marked `Manual:` need a person with Narrator, Accessibility Insights (S344) or the
Windows contrast themes and are never counted as automated passes.

Contrast formula (S335 glossary): each 8-bit channel c is scaled to c/255 and linearized as c/12.92 when at most
0.04045, else ((c+0.055)/1.055)^2.4; relative luminance L = 0.2126 R + 0.7152 G + 0.0722 B; contrast ratio =
(L1 + 0.05)/(L2 + 0.05) with L1 the lighter colour. Targets: 4.5:1 for normal text, 3:1 for large text (18 pt, or 14
pt bold) and for UI component and graphic boundaries (1.4.11). The contrast table recomputes these from the colour
constants in the current code. Semi-transparent note fills are computed as integer-rounded linear blends of the 8-bit
sRGB channels (opacity = (80 + velocity)/255, as set in the piano roll), which assumes gamma-space compositing as in
Qt's default raster painting; values are calculations, not screen measurements. The light theme uses the platform
style palette rather than code constants, so its pairs are not computed here and belong to the runtime contrast
validation of MG-533.

## Desktop checklist

| ID | Requirement | Reference | Measurable criterion | Qt mapping | Test | Features |
|---|---|---|---|---|---|---|
| A11Y-01 | Every icon-only control and image has a text alternative | WCAG 1.1.1; S337 | 100% of icon-only buttons and actions have a non-empty accessible Name | setAccessibleName on widgets, QAction text or tooltip for icon actions | Automated: walk all widgets and actions of the main window and assert a non-empty Name for each icon-only control | MG-529 |
| A11Y-02 | Structure shown visually (track lists, tables, sections) is exposed programmatically | WCAG 1.3.1; S336; S340 | Track list, note list and proposal tables expose table or list roles with row and column count equal to the visible data | Standard item views (QTableView, QListView) instead of painted lists; header labels set | Automated: compare accessible row count with the model row count for fixture projects | MG-529, MG-531 |
| A11Y-03 | Colour is never the only cue for track identity, active/ghost layer, lock, selection or proposal state | WCAG 1.4.1; S338 | Each of the 5 states has at least 1 noncolour cue (text label, glyph, outline or pattern) | Painted cues in the roll and timeline; state words in accessible names | Automated: render each state to an image in grayscale and assert the states remain pairwise distinguishable; enumerate states with cues | MG-532, MG-412 |
| A11Y-04 | Text contrast meets the minimum | WCAG 1.4.3; S335 | Text against its background at least 4.5:1, large text at least 3:1, for every theme token pair | Theme tokens applied through QPalette; no literal colours in paint code | Automated: compute ratios for all token pairs of every built-in theme | MG-533, MG-403 |
| A11Y-05 | UI component boundaries, focus indicators and note graphics meet non-text contrast | WCAG 1.4.11; S335 | Note fill, outline or edge against roll background at least 3:1 at every velocity; control borders at least 3:1 | Velocity shown by a separate cue (bar or label) rather than fill opacity alone | Automated: compute fill or outline contrast for velocities 1-127 in every theme | MG-533, MG-410 |
| A11Y-06 | Everything works from the keyboard, including note creation, selection, move, resize, velocity and track switching | WCAG 2.1.1; S336 | Each of the 7 piano-roll operations has a documented key binding and succeeds in a keyboard-only test | Focus policy StrongFocus; key handling for a note cursor; QAction shortcuts | Automated: keyboard-only fixture script creates, selects, moves, resizes and deletes a note and switches track | MG-527, MG-530 |
| A11Y-07 | Focus can always leave every widget | WCAG 2.1.2 | From every focusable widget, Tab or Shift+Tab or Esc moves focus out within 1 key press (documented exceptions only) | Canvases must not swallow Tab; QWidget::focusNextPrevChild honoured | Automated: tab-cycle test asserts no focus trap across the main window | MG-528 |
| A11Y-08 | Single-character shortcuts can be turned off or remapped or are scoped to the focused widget | WCAG 2.1.4 | All printable-key shortcuts (e.g. Space for play, N for focus mode) are either focus-scoped or remappable in the keyboard action map | Qt::WidgetWithChildrenShortcut context or user-editable key map | Automated: list shortcuts without modifiers and assert scope or remap entry | MG-527, MG-538 |
| A11Y-09 | Moving or auto-updating content (playhead follow, meters, progress) can be paused, stopped or hidden | WCAG 2.2.2; S339 | Every animation or auto-scroll longer than 5 seconds has a pause or off control; reduced motion stops non-essential animation | Reduced-motion setting from QAccessibilityHints motionPreference (Qt 6.12+) or the existing user toggle | Automated: with reduced motion on, assert follow-scroll and animated transitions are disabled | MG-536, MG-428 |
| A11Y-10 | Focus order follows the visual and task order | WCAG 2.4.3 | Tab order of the main window matches the documented order (header, track list, roll, inspector, inbox) with 0 out-of-order stops | QWidget::setTabOrder per workspace layout | Automated: record the Tab sequence and compare with the documented order | MG-528 |
| A11Y-11 | Keyboard focus is always visible | WCAG 2.4.7; S335 | Focused control and focused note show an indicator whose changed pixels contrast at least 3:1 with the unfocused state and are at least 2 px thick (2.4.13 stretch) | Focus frame from style; painted focus outline in canvases | Automated: render focused vs unfocused widget and compute indicator contrast and thickness | MG-528, MG-533 |
| A11Y-12 | Focused element is not hidden by docks, overlays or popups | WCAG 2.4.11 | Focused widget rectangle is at least partly visible (intersection area greater than 0) after each focus move | Ensure-visible scrolling in roll and lists; overlays never cover the focus target | Automated: after each Tab, assert the focus widget's visible region is not empty | MG-528, MG-402 |
| A11Y-13 | Dragging actions have a single-pointer or keyboard alternative | WCAG 2.5.7 | Note move, note resize, region selection and dock rearrangement each have a non-drag alternative (inspector fields, key commands or menu) | Inspector spin boxes for start, length and pitch; key commands | Automated: perform each operation without drag events in a fixture | MG-421, MG-419, MG-399 |
| A11Y-14 | Pointer targets are large enough | WCAG 2.5.8; S336 | Interactive controls at least 24 x 24 effective pixels at 100% scaling, or spaced so a 24 px circle does not overlap another target; notes smaller than that have an equivalent in the note list | Minimum sizes in the design system; note list equivalent for small notes | Automated: enumerate visible controls and check size or spacing at 100% scaling | MG-534, MG-312 |
| A11Y-15 | Input errors are identified in text | WCAG 3.3.1 | Every refused edit or invalid field shows a text message naming the item and the reason within 1 interaction | Status text near the editor plus accessible alert; never silent refusal | Automated: a locked-note edit attempt produces a text message and an announcement event | MG-537, MG-313 |
| A11Y-16 | Custom-painted canvases expose name, role, value and children | WCAG 4.1.2; S337; S340 | Piano roll exposes 1 child element per visible note with role, Name containing pitch, bar and beat, length, velocity, track and lock state; ControlType visible in UIA | QAccessibleInterface for the roll with child interfaces, installed via QAccessible::installFactory; value and selection events after commits | Automated: query the roll's accessible interface and compare child count and names with the fixture notes | MG-530, MG-531 |
| A11Y-17 | Status messages are announced without moving focus | WCAG 4.1.3; S336 | Save state, task completion and refusal messages raise an accessibility announcement event while focus stays put (0 focus changes) | Status label with accessible role plus announcement or value-change events | Automated: trigger a status change and assert an event is emitted and focus is unchanged | MG-537, MG-400 |
| A11Y-18 | Windows high contrast is honoured | S342; S343 | When the system high-contrast flag is on, 100% of painted colours come from system pairs (WindowText on Window, HighlightText on Highlight); track identity remains visible through labels and patterns | Detect via QAccessibilityHints contrastPreference (Qt 6.10+) or SPI_GETHIGHCONTRAST in GUI code (never mg_core); react to palette change events | Automated: simulate the high-contrast flag and assert palette-derived paint colours; Manual: run all 4 Windows contrast themes | MG-533, MG-403 |
| A11Y-19 | Text scales with the platform | WCAG 1.4.4; S336 | At 200% Windows text scaling, no text is clipped in the main window, dialogs and inspector (0 clipped labels) | Layouts with size policies; no fixed pixel heights for text | Manual: set Windows text size to 200% and review each workspace | MG-535 |
| A11Y-20 | Reduced motion is respected | WCAG 2.3.3; S339 | With the reduced-motion setting on, 0 non-essential animations run (menu, dock, scroll easing) | QApplication effects disabled; motionPreference or the existing user toggle | Automated: assert animation flags are off when reduced motion is set | MG-536 |
| A11Y-21 | Screen-reader smoke test of the main journey | S341; S340 | With Narrator on (Windows logo + Ctrl + Enter), the window title, focused track, focused note and a status message are read; Narrator + Tab reads the current item | Accessible names, roles and events from A11Y-01, A11Y-16, A11Y-17 | Manual: Narrator script on a fixture project; results recorded as manual evidence | MG-540 |
| A11Y-22 | UI Automation tree is complete and named | S340; S344 | Accessibility Insights FastPass reports 0 failures for name, role and keyboard rules on the main window | Qt UI Automation bridge with the interfaces above | Manual: FastPass and Live Inspect runs recorded with tool version | MG-540 |
| A11Y-23 | Changes of context only on explicit action | WCAG 3.2.1 | Moving focus never opens a dialog, switches workspace or starts playback (0 context changes on focus) | No side effects in focusInEvent handlers | Automated: tab through all widgets and assert no dialog or workspace change | MG-528 |

## Contrast measurements

| ID | Context | Foreground | Background | Ratio | Target | Result | Colour source |
|---|---|---|---|---|---|---|---|
| C01 | Dark theme window text | #FFFFFF | #252526 | 15.31:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:30` `QPalette::WindowText` |
| C02 | Dark theme editor text | #FFFFFF | #1E1E1E | 16.67:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:31` `QPalette::Text` |
| C03 | Dark theme button text | #FFFFFF | #353535 | 12.27:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:32` `QPalette::ButtonText` |
| C04 | Dark theme highlighted text | #000000 | #2A82DA | 5.30:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:33` `QPalette::HighlightedText` |
| C05 | High-contrast theme editor text | #FFFF00 | #000000 | 19.56:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:36` `Qt::yellow` |
| C06 | High-contrast theme window text | #FFFFFF | #000000 | 21.00:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:35` `QPalette::WindowText` |
| C07 | High-contrast theme highlighted text | #000000 | #00FFFF | 16.75:1 | 4.5:1 | meets | `specs/533-mg-533-contrast-validation/research.md:38` `Qt::cyan` |
| C08 | Dark theme note fill, velocity 1, on roll base | #223E5A | #1E1E1E | 1.51:1 | 3:1 | below | `src/gui/editors.cpp:104` `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:345` `setAlpha` |
| C09 | Dark theme note fill, velocity 96, on roll base | #2663A0 | #1E1E1E | 2.68:1 | 3:1 | below | `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:343` `setAlpha` |
| C10 | Dark theme note fill, velocity 127, on roll base | #286FB7 | #1E1E1E | 3.21:1 | 3:1 | meets | `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:345` `setAlpha` |
| C11 | High-contrast theme note fill, velocity 1 | #005151 | #000000 | 2.30:1 | 3:1 | below | `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:350` `setAlpha` |
| C12 | High-contrast theme note fill, velocity 64 | #009090 | #000000 | 5.39:1 | 3:1 | meets | `src/gui/editors.cpp:105` `src/gui/mainwindow.cpp:350` `setAlpha` |
| C13 | High-contrast theme locked note, velocity 1 | #515151 | #000000 | 2.65:1 | 3:1 | below | `src/gui/editors.cpp:104` `specs/533-mg-533-contrast-validation/research.md:39` `QPalette::Mid` |

Reading: theme text pairs in the dark and high-contrast themes exceed 4.5:1, but note fills drawn with
velocity-dependent opacity fall below the 3:1 graphics target at low velocities (by calculation: dark theme below
velocity 116, high-contrast theme below velocity 20), which is why A11Y-05 asks for a separate velocity cue. The dark theme does not set the Mid colour used for
locked notes, so that pair depends on the platform style and is left to runtime validation (MG-533).

MG-533 update (2026-12-01): rows C01-C07 and C13 measure the baseline palette, which MG-533 replaced with the design
tokens; their colour source now cites the baseline code as recorded in the MG-533 research notes. The current
studio palette is audited in [contrast-audit.md](../ux/contrast-audit.md).

## Limitations

- WCAG is normative only for web content; desktop use follows the informative WCAG2ICT note, and its text for 1.4.3
  and 2.4.13 was not read in this pass.
- Qt accessibility documentation read is for Qt 6.12; MidiGenesis baselines Qt 6.5+, so contrast and motion hints need
  version-gated fallbacks. That Qt uses UI Automation on Windows is known from Qt sources, not from the pages read.
- Contrast values assume gamma-space compositing and integer rounding; on-screen results can differ with display
  colour management.
- No manual review (Narrator, Accessibility Insights, contrast themes) was done here; those items stay open for MG-540.
- Passing automated checks does not establish conformance or usability for any person.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Criteria are design targets derived from standards
and platform documentation; contrast values are calculations from code constants; manual checks are labelled
`Manual:` and are pending, owner-only activities reported separately from automated results.
