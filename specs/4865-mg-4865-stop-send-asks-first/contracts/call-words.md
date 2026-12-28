# Contract: the words about a cancelled request

1. A cancelled result says one of:
   - "Call N was started with Claude Code and counts as a call.", then "What Claude Code had written so far is saved in FILE." when there is a
     saved stream and no saved reply
   - "The window was closed before Send, so this request was not sent." It speaks of this request only, since a paid one may have come before it.
   - "The request had been sent to the Claude API (RECORD) and may be charged."
2. A saved reply is named by the window that shows the result, as before this feature.
3. "Nothing was written and nothing will be resent." follows that sentence and never stands in its place.
4. A Stop before Claude Code has started: MG-4936, contracts/send-window.md.
