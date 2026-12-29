# Contract: the status bar's fit

## Texts (MG-536, unchanged)

For a status bar with the fit installed, after it has settled:

1. Every control given texts by `setStatusBarTexts` or `setStatusBarSpokenTexts` shows either its full or its short text.
2. Starting from all full texts, controls are shortened one at a time, lowest rank first (`setStatusBarCompactRank`, 0 when
   not set), then in the order they were made, while the bar's need is wider than its content width. The need is the sum,
   over the bar's direct visible child widgets other than a size grip and windows, of the larger of size hint width and
   minimum size hint width, plus 6.
3. A control's tooltip and accessible description are its full text (`setStatusBarTexts`).
4. A spoken control (`setStatusBarSpokenTexts`) has the full text as its accessible name while it shows a short text that
   differs from the full one, and an empty accessible name otherwise.
5. `statusBarCompact(bar)` is true when at least one control was shortened.

## Settling (MG-5287, new)

6. A fit whose inputs (see data-model.md, fit key) are the same as when the last fit ended changes nothing.
7. Hence a bar left alone is laid out at most 5 times in one second, counted from 200 ms after it was shown or last changed.
8. A change of the bar's width, its font, a control's texts, a text set on a control directly, the visibility of a counted
   widget or the size of a counted widget still leads to a fit, as today. A rank change alone asks for no fit, as today; the
   next fit, whatever starts it, uses the new rank (it is part of the key, so that fit is not skipped).
