# Research: MG-4051

## R1 Fault confirmed (2026-12-22, slot 7)
src/gui/mainwindow.cpp:1771 and :1842 write `planNote` into the song's metadata only; the finish handler (:1549-1568) shows
"Compose done (plan: algorithmic)" and posts notices for engine fallbacks and pad/bass repairs, never the plan fallback.
src/ai/provider/structured.cpp:495 writes "provider plan rejected (<code>); algorithmic fallback": no kind, no "not resent".

## R2 Every writer of planNote (AC-2)
`git grep planNote -- src`: only src/gui/mainwindow.cpp:1771 (Compose with Claude) and :1842 (Compose with the local model).
Both are announced by the one function. No other writer exists.

## R3 Where to read the reason
Decision: read the song's `planProvenance`/`planNote` in the finish handler (the completed song carries them).
Alternative: a new shared result slot through `startComposeJob` (rejected: changes signatures in a file another slot edits).

## R4 What counts as a failure to announce
Decision: `planProvenance == "algorithmic"` and the note begins with "provider " (both routes' failure notes). "no provider
configured" and "cancelled" are not announced as failures.
