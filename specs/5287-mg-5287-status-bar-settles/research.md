# Research: The status bar settles when it is narrow

## R1. Why the bar never settles

- **Finding** (read at 4aab945a0d, `src/gui/status_bar_fit.cpp:49-94`): the fit object filters the bar's `Resize`, `Show`,
  `FontChange`, `LayoutRequest` and `ChildAdded` events and runs `fit()` once per turn of the event loop. `fit()` sets every
  opted-in control's full text, then the short text of the lowest ranks until the bar fits. On a narrow bar the first step
  changes texts that were short and the second changes them back; each change of a label's or button's text asks its parent
  (the bar) for a new layout, so the next `LayoutRequest` arrives and the fit runs again, without end. On a wide bar nothing
  changes, so nothing is asked (the Mac's 0 at 1600 px).
- **Measured** (Mac note of 87161ae095): 25,492 layouts in 2 s at 420 px, one core fully busy.

## R2. Which repair

- **Decision**: keep a key of the fit's inputs, taken at the end of each fit, and return at once when the key at the start
  of a fit is the same. The key holds the bar's content width, and for every widget that the fit's sum counts (direct,
  visible, not a size grip, not a window) its address, size hint and minimum size hint; and for every opted-in control its
  address, full text, short text, rank, font, the text it shows and whether it shows the short one (the font because the
  width of the text not shown changes with it; reader's finding 2).
- **Rationale**: the fit's result depends only on these: it always starts from the full texts, so the outcome doesn't
  depend on what was shown before. Taking the key after the fit's own changes means the layout request those changes cause
  finds the same key and stops there. Any change from outside (a new text, a font, a widget shown or
  hidden, a resize, a rank, a text set straight on the control) changes the key, so the fit runs as today.
- **Alternatives considered**:
  - Measure without setting the text (compute each control's width for both texts, then set each text once). Rejected as
    the first step: a label's or button's width for a text depends on its style, margins and icon, so measuring without
    setting it means copying Qt's size rules; the key repairs the loop without that.
  - Stop filtering `LayoutRequest`. Rejected: a widget without short text (the save status) changes its size only through a
    layout request, and the fit must then run again (FR-003).
  - A guard flag while the fit runs. Rejected: the layout requests arrive after the fit has ended (they are posted), so a
    flag set during the fit doesn't see them.

## R3. How to count layouts in a test

- **Decision**: a second event filter on the bar counts `QEvent::LayoutRequest`; the test waits 200 ms after showing or
  changing the bar, then counts for one second with the event loop running (`QTest::qWait`).
- **Rationale**: a layout request is what each loop turn starts with, and the Mac counted layouts. Offscreen, layout requests
  are posted and handled like on a screen.

## R4. How to check "the texts of today"

- **Decision**: the test computes the expected texts with the MG-536 rule (the spec's FR-002): starting from all full texts,
  shorten controls in rank order (then creation order) while the sum over the bar's counted widgets of the larger of size
  hint and minimum size hint, plus 6 each, is wider than the bar's content width. The widths of each text are measured on
  probe widgets of the same type, font and style, apart from the bar. It then compares each control's text, tooltip and
  accessible description (the full text) and a spoken control's accessible name, and the bar's compact flag.
- **Rationale**: the rule is the spec, not the code; a probe keeps the measurement from changing the bar.

## R5. A real studio window

- **Decision**: one test slot opens the studio window (offscreen, temporary settings and workspace, no audio, no provider)
  at 420 px wide and counts the status bar's layout requests after it settles; it checks that the bar really is compact
  there, so the count isn't taken on a bar that fits.
- **Rationale**: the fault was measured on the real window; a test bar alone could miss a control the window adds.
