# Research

## Where the clock stops

- **Decision**: at the end of the window's update request, in which the widgets paint and flush; on a screen the bench then
  waits for the compositor's next pass (`DwmFlush`).
- **Rationale**: the flush is the last moment the program itself can see on every system; the compositor's pass is the last
  moment the system reports without extra hardware.
- **Alternatives considered**: end of paint (that is the planted fault: the hand-over is missing); a frame-timing capture
  tool (a download, and an operator's step); a light sensor (hardware).

## Where the clock starts

- **Decision**: at the posting of the event to the window's queue.
- **Rationale**: it holds the wait in the queue. Moving the real mouse would disturb the person at the machine and does not
  work without a screen.
- **Alternatives considered**: calling the handler directly, as MG-545 does; it leaves out queue, update and flush.

## Proof that the number is not the paint

- **Decision**: a known wait before the input is handled. The wait is outside paint, so each sample must be longer than its
  paint by at least the wait. This holds on any load.
- **Alternatives considered**: comparing the two numbers without a wait: true by construction, but the difference can be so
  small that rounding hides a swapped value.

## Render condition

- **Decision**: the preview stream renders with no limit on chunks ahead, and a sample counts only when the render still runs
  after it.
- **Rationale**: with the normal limit the worker soon sleeps, and the condition would be idle under another name.
