# Research: MG-2211

## R1. What makes an entry
- Decision: 0.6 seconds without a further change, or going back or forward earlier than that.
- Rationale: one scroll gives many small changes; a person thinks of the place they stopped at.
- Alternatives: every change (unusable), only explicit bookmarks (not a history).

## R2. Playback
- Decision: the roll reports when it scrolls because of the playhead; the shell ignores those changes. When the shown
  view has drifted that way, Alt+Left first returns to the view the person chose.

## R3. Keys
- Decision: Alt+Left and Alt+Right as window commands, as in browsers and code editors. In the roll they did the same as
  the plain arrows (with snapping flipped), which stay available as Left and Right.

## R4. Existing saved view (MG-404)
- Decision: unchanged. It stores one view per song across sessions; the history lives in the window.
