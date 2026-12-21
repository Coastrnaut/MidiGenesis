# Research

## Which clock

- **Decision**: the steady clock around the studio's own services, in thousandths of a millisecond.
- **Rationale**: the existing check counts whole milliseconds, too coarse for jitter of a virtual cable. The driver's time
  stamps are whole milliseconds as well and leave out the program's own queue.
- **Alternatives considered**: changing MidiLoopbackCheck to a finer clock: its limits (20 ms, whole numbers) are its contract.

## Which jitter

- **Decision**: standard deviation, p95 minus p50 and most minus least, all over the notes that came back.
- **Rationale**: one number hides either rare long delays or steady small changes. A mean alone hides both.

## One note at a time

- **Decision**: the next note leaves after the last one is back or lost.
- **Rationale**: no note can be mistaken for another, and one slow note does not push the next.
- **Alternatives considered**: a note every 10 ms, as the check does; good for finding lost notes under load, not for a
  clean round trip.

## Stand-in

- **Decision**: the existing mock ports, with a clock that only the known delays move.
- **Rationale**: exact on any load. Real waiting would make the test depend on the machine.
