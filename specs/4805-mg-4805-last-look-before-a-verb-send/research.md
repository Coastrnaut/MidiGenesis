# Research: MG-4805

## R1 The panel's Cancel instead of moving the reset

- Decision: the panel sets its own mark when Send starts and at Cancel; the look reads it. The route's reset stays.
- Rationale: the reset belongs to every request on the shared connection. The mark is asked after the reset, and a Cancel after the look reaches the connection itself, which refuses. So no moment is left open.
- Alternatives: clearing in the panel before the send. The transport would need a second call that every stand-in has to make in the right order.

## R2 Two places for the Claude API

- Decision: ask before the reservation, and again inside the connection after the wait for its turn.
- Rationale: the first keeps the budget and the records clean in the usual case. The second covers the wait. Held back there, the reservation is released as not sent, also when a Cancel came at the same time. A Cancel during the wait never reaches the look: the connection answers it itself, and says that nothing left. The route takes its word and releases the reservation; it books a Cancel as uncertain only when the connection does not say so.

## R3 Stop in the Claude Code route

- Decision: `cancel()` leaves a mark; it is read after the program check and right before the call is counted. The window clears it when Send is pressed, and the end of a send clears it.
- Rationale: clearing at the start of `send()` would lose a Stop between the press and the thread's start.

## R4 Asking the window from the sending thread

- Decision: `inWindowThread` of MG-4749, with a mark that the panel sets when it is destroyed.
- Rationale: the song is read only in the window's thread, and closing never waits for itself.
