# Data Model: Pad and bass degeneracy guard

| PadBassFinding | Type | Meaning |
|---|---|---|
| code | string | pad_bass.long_run, pad_bass.single_pitch_window |
| bar | int | absolute bar where the run or window starts |
| pitch | int | the repeated pitch |

`ComposeRequest::guardPadBass` (bool, default false). Report note: "section <label>: <track> degenerate line repaired (N notes re-pitched)".
