# Contract: `pickup` part of `midigenesis.adherence_instrument/1`

Present only when the plan sets PICKUP; every other field keeps its place and value, and the schema name stays:
    "pickup": {"requested": {"length": "1/4", "ticks": 480}, "realised_ticks": 480, "downbeat_tick": 480,
               "first_note_tick": 0, "margin_ticks": 480, "sounds_before_downbeat": true}
Never listed in `failed`; not read by the baseline. Same output from `midigenesis studio adherence` and MCP
`evaluate.adherence` (one builder).
All ticks are in the song's PPQ; `ticks` and `realised_ticks` are null when the length is no whole number of them. `downbeat_tick` is the end
of the song's pickup bar, a first bar shorter than the second; else 0. `first_note_tick` and `margin_ticks` are null for a song without notes.
