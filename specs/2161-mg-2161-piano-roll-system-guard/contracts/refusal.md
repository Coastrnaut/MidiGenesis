# Contract: refusal signal

`editRefused("pianoroll.active_track_changed", message)` is emitted once per refused gesture, before the view shows the new
active track. The edit sink is not called. `statusText()` starts with the same message.

In the Studio window the text of every `editRefused` of the layered roll is also the text of the window's status bar (FR-008).
