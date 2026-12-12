# Contract: cell scope (MG-3436, shared with MG-3437)

- Text: `TRACK:N` or `TRACK:N-M`; the last `:` separates; `1 <= N <= M <= 1000000`; the track name is not empty.
  Anything else: `smf.scope.syntax`.
- Bars count from 1 at tick 0. A time signature starts a new bar; before the first one the metre is 4/4. Two different
  time signatures on one tick, a numerator of 0 or a bar that is not a whole number of ticks: `smf.scope.metre`.
- Track: the exact name bytes of one track. None: `smf.scope.unknown_track`. Two or more: `smf.scope.ambiguous_track`.
- Located cell: track index and the half-open tick range `[begin, end)`.
- A note belongs to the cell when its note-on tick is in the range; its note-off (first in, first out per channel and
  key) goes with it. A note-on without a note-off belongs by its own tick; a note-off without a note-on is outside. Every
  other event is outside.
- Outside bytes: the file with every chunk kept raw, except the cell's track: its remaining events, each as an absolute
  tick (variable-length quantity) and the event's bytes. Two files agree outside the cell exactly when these are equal.
- Plan cell: track and section name of a plan give the scope above; unknown names: `smf.scope.unknown_cell`.
- Equal outside bytes do not say which notes inside the cell changed.
