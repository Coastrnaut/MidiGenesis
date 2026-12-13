# Contract: refusal signal

`editRefused("pianoroll.active_track_changed", message)` is emitted once per refused gesture, before the view shows the new
active track. The edit sink is not called. `statusText()` starts with the same message.
