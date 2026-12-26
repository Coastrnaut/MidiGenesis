# Contract: closing the Claude Code window during a send

1. The Cancel button is off during a send. Escape and the close button open the question "The AI is still working" with "Stop the request and close" and "Keep the window
   open" (preset, and the answer for Escape).
2. Stop ends the send once, waits for its end, and closes the window. No second question appears meanwhile.
3. A cancelled result says one of: "Call N had been sent to Claude Code and counts as a call." (with the saved file, if there is one),
   "The window was closed before Send, so nothing was sent.", "The request had been sent to the Claude API (record) and may be charged."
4. "Nothing was written and nothing will be resent." follows that sentence and never stands in its place.
