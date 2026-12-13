# Contract: isolation and wheel

- Keys in the layered roll: I = only the active track and the tracks of selected notes, on and off; Shift+I = only the bars of the selected
  notes, on and off; Esc = cancel a held gesture, else end the isolation, else clear the selection.
- Studio window: button `rollIsolate` in the bar of the editor tab row, with a menu of the same three commands. Its text is "Isolate", or
  "Isolated" while something is isolated.
- Text: "Isolated: track 2 B; bars 1, 3 to 4. Press Escape to show everything." It is drawn in the roll and is part of the
  accessible description.
- Refusals through the roll's refusal signal: `pianoroll.isolate_no_track`, `pianoroll.isolate_no_selection`,
  `pianoroll.outside_isolation`.
- Wheel: an event continues a scroll when its phase is update, momentum or end, or, without phase, when both it and the event before have a time
  and lie at most 150 ms apart. Then Ctrl and Alt do not zoom if the event before scrolled.
