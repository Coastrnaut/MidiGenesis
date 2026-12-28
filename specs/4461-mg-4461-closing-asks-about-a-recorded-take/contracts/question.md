# Contract: the question about a waiting take

- Title: "A recording isn't decided yet"
- Text: "%n recorded note(s) for the track %1 are only in this window. If you close the studio now without keeping them, they are lost."
- Buttons: "Keep recording" (as played), "Discard recording", "Go back" (default, Escape, close button)
- Object name for tests and screen readers: `recordedTakeDropBox`
- Status bar after Go back: "Not closed: a recording waits for your decision."
- Status bar after a refused Keep: "Not closed: the recording was not kept: %1" with the recorder's reason.
