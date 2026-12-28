# Research: the send window

## D1: a sentence, not a question

- **Decision**: Escape and the close button only name the Stop button (ruling 324).
- **Rationale**: a question over a running send is one more place where a habit can stop paid work; the Stop button is there already.
- **Alternatives considered**: "Stop the request and close" or "Keep the window open" (MG-4865's first plan, replaced by the ruling).

## D2: who joins the thread

- **Decision**: the thread belongs to the window; the job that both share holds only the result.
- **Rationale**: a job that holds its own thread can be released last by that thread, which then joins itself and ends the program.
- **Alternatives considered**: a detached thread (rejected: the route could be gone while it still runs).

## D3: the route is used by reference

- **Decision**: the thread owns copies of the preview and the reading, and refers to the route.
- **Rationale**: the window waits for the thread before it goes, and the transport keeps the route alive longer than the window.
- **Alternatives considered**: shared ownership of the route by the window (rejected: tests and callers own it by value).

## D4: an outcome that outlives the window

- **Decision**: the window shares its outcome; the transport reads it there after the window has ended in any way.
- **Rationale**: a window with a parent is destroyed with it, also while it is shown modally; asking it afterwards is not possible.
- **Alternatives considered**: a signal at the end (rejected: signals of a window that is being destroyed don't arrive).

## D5: a Stop before the start

- **Decision**: the route remembers a Stop from the press of Send until the send ends, and looks at it right before the call is counted.
- **Rationale**: the request exists only after Claude Code was asked about itself; a Stop before that had nothing to stop.
- **Alternatives considered**: repeating the Stop from the window only (kept as a second guard; by itself it depends on timing).
- The code is the one of MG-4805, so that the branches join without a second rule.

## D6: the same pattern in other windows (read, not run)

| Window | Finding |
|---|---|
| Usage reading in the send window | used the window from its thread; repaired here |
| Revision request panel | copies, but the reply is lost with the panel: MG-4956 |
| Variant panel | closing waits for the generator without stopping it: MG-4956 |
| Album loop panel | uses the panel from its thread, offline work only; the panel waits before it goes |
| Factory Run page | guarded pointer; joined by the page, with a guard against joining itself |
| AI panel, brief editor, AI song, composer session, Connect Claude, factory Ask window | copies; each waits or cancels before it goes |
