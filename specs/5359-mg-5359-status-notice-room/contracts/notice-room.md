# Contract: room for the notice

Adds to `specs/5287-mg-5287-status-bar-settles/contracts/status-bar-fit.md`. Its rules 1 to 8 hold unchanged while the bar has no notice, except for
rule 9 below: the AI button with waiting approvals.

1. With a notice, the bar's need in rule 2 also counts the room for the notice (data-model.md) and the size grip.
2. If the need is still wider than the bar when every field is short, fields with a step-aside rank get the width 0, lowest rank first, then in the
   order they were made, until the need fits. A field aside counts with 0 plus the spacing.
3. A field doesn't step aside when it has no rank, has the keyboard focus, or when the time of this notice is up.
4. A field aside stays visible for Qt (`isVisible()`), keeps its text, accessible name, description and Tab stop.
5. When the notice ends or its time is up, or the field gets the focus, a fit follows by itself.
6. `setStatusBarStepsAside(control, rank)`: a rank of 0 or more takes part; a negative rank ends it.
7. `setStatusBarNoticeTime(bar, ms)`: how long fields may stay aside for one notice; ten seconds when not called (tests use less).
8. `statusBarAside(control)` is true while the field is aside. `clippedText` leaves such a label out.
9. The AI button has the short text "AI" only while no approval waits. With one or more, its short text is its full text, so rule 2 of
   `specs/5287-mg-5287-status-bar-settles/contracts/status-bar-fit.md` never shortens it. This holds with and without a notice.
