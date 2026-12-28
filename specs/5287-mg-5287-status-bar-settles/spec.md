# Feature Specification: The status bar settles when it is narrow

**Feature Branch**: `feat/mg-5287-status-bar-settles`

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5287 (reserved by the lead for early gate 13): "The status bar settles when it is narrow." Measured on the Mac
(docs/lab/macos.md on origin/platform/macos-arm64, note of 87161ae095).

**The fault in this version** (measured, and read in the code): when the window's status bar is too narrow for the full texts
of its controls, the bar never stops laying itself out. Each time it checks the fit, it first puts every control back to its
full text and then shortens them one at a time; each change asks the bar for a new layout, and that layout starts the next
check. At 420 px wide the bar was laid out 25,492 times in 2 seconds, with one processor core fully busy and nobody touching
anything. At 1600 px it was laid out 0 times, because nothing changes there.

## Clarifications

### Session 2026-12-28

Autonomous run: each answer is a careful default, not an answer of the owner.

- Q: What is "a handful" of layouts? → A: at most 5 counted layouts of the bar in the second after it has had its first chance
  to settle, at every width tested. Today the narrow bar has thousands in that second; a settled bar has 0 or 1.
- Q: May the repair show different texts from today? → A: No. Which controls are short, in which order they get short, and the
  full text in the tooltip and the accessible description stay as today at every width. Only the endless repetition goes.
- Q: Are other places with the same pattern repaired here? → A: No. They are listed in the plan, with what each does, so that
  each can get an id of its own if it is a fault. This feature changes the status bar's fit only.
- Q: Does a text change, a change of the font or the language, or a resize still update the bar? → A: Yes, each of them is a
  reason to check the fit again; only a check whose inputs (the bar's width, its font, the texts of the controls and the sizes
  of the other widgets) are the same as at the last check does nothing.
- Q: When does the second in which layouts are counted begin? → A: 200 ms after the bar was shown, or after the last change
  (a width, a text, the font), once the window has handled the events waiting until then. That is its first chance to settle;
  a correct bar has done its one or two layouts by then.
- Q: How is "a language whose words are longer" tried, with a real translation? → A: no translation file: the controls get
  longer full and short texts, as a translation would give them. The rule doesn't depend on the language, only on the texts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A narrow window costs no processor time (Priority: P1)

A person works with a narrow studio window, or with large text, so the status bar shows the short texts of its controls. They
leave the window alone. The studio uses no processor time for the status bar, and the bar shows the same texts as before.

**Why this priority**: a fully busy core drains a laptop's battery and slows every other part of the window, with nothing on
the screen to explain it.

**Independent Test**: show a status bar with controls that have a full and a short text, at a width too narrow for the full
texts, let it settle, then count how often it is laid out in one second; compare its texts with the texts that the same bar
shows today.

**Acceptance Scenarios**:

1. **Given** a status bar too narrow for the full texts, **When** it has been shown and left alone, **Then** it is laid out at
   most 5 times in the following second, and its controls show the same short and full texts as today.
2. **Given** the same at several widths (wide enough for all full texts, a little too narrow, and much too narrow), **When** it
   is left alone at each, **Then** each settles within the same bound, with the texts of today at that width.
3. **Given** a settled narrow bar, **When** a control's text changes, **Then** the bar checks its fit again, shows the new text
   (short or full as today), and settles again within the same bound.
4. **Given** a settled narrow bar, **When** its texts change to longer ones, as a language with longer words gives them,
   **Then** it shortens as many controls as it needs and settles within the same bound.
5. **Given** a settled narrow bar, **When** it is made wide again, **Then** every control shows its full text again and the bar
   settles within the same bound.

### Edge Cases

- A bar so narrow that even all the short texts don't fit: every control shows its short text, as today, and the bar settles.
- A control is hidden or shown, or a widget without short text (the save status) changes its text: that is a reason to check
  again, and the bar settles after it.
- The font changes (larger text): a reason to check again, and the bar settles after it.
- The full text and the short text of a control are the same: the control never changes, and the bar settles.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A status bar that is left alone MUST be laid out at most 5 times in one second after it had its first chance to
  settle (200 ms after it was shown or last changed), whatever its width.
- **FR-002**: The texts shown MUST be as today at every width: the same controls short, shortened in the same order (lowest
  rank first, then in the order they were made), and the full text kept in the tooltip and the accessible description; a
  control whose text is its spoken name has its full text as accessible name while it shows a short text that differs
  from the full one, and no accessible name of its own otherwise.
- **FR-003**: A change of the bar's width, its font, a control's full or short text, a text set on a control directly,
  the visibility of a widget in it, or the size of a widget without a short text MUST still lead to a new check of the fit,
  as today. A rank change alone asks for no check, as today; the next check takes it into account.
- **FR-004**: A check MUST change nothing, and so ask for no new layout, when everything FR-003 names is the same as when
  the last check ended: the bar's width; the size and visibility of each widget the fit counts; and each control's full and
  short texts, rank, font and the text it shows.
- **FR-005**: Other places in the window's code where a layout or resize handler changes texts or sizes MUST be listed in the
  plan (file, what changes, whether it can repeat by itself) and MUST NOT be changed by this feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At each tested width (the full texts fit; a little too narrow; much too narrow; 420 px), and in a real studio
  window made as narrow as it can be (asked for 420 px; where its least width is larger, as at the Windows test font,
  870 px, it stops there, and its real width is printed and checked) whose bar shows short texts, a bar left alone is laid out at most 5 times in one second; today the
  narrow cases are laid out thousands of times.
- **SC-002**: After a text change, a change to longer words and a resize back to wide, the bar again is laid out at most 5
  times in the following second.
- **SC-003**: At every tested width and after every tested change, the texts shown are those that today's rule gives (checked
  control by control).
- **SC-004**: The test that counts the layouts fails against today's code and passes after the repair.

## Assumptions

- The status bar's rule of MG-536 (which controls get short, in which order) is right and stays.
- The test counts layouts of the bar on a window shown without a screen (offscreen), which counts the same layout requests as
  a window on a screen.
- No new words a person sees; no provider, no network, no stored data; the Qt-free core is untouched.
- The bound of 5 leaves room for the one or two layouts that a real change needs, so a test never fails on a correct bar.
