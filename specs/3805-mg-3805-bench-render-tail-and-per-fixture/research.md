# Research

## Tail from the audio

- **Decision**: render from the last note's end to the end of the render and take the last frame above -60 dB of full scale.
- **Rationale**: the same samples on every run, so the number does not depend on the machine.
- **Alternatives considered**: `tailSeconds` of the options: it is how much is rendered, not how much is heard; both are shown.

## Preemption through the preview stream

- **Decision**: start the large project's stream, read its first block, cancel it (the claim), read again, then start the
  small song's stream and read its first block. Two clocks from the claim.
- **Rationale**: this is what the studio does when another song claims its preview. The old render stops only between two
  chunks, so its waiting time holds the rest of a chunk.
- **Alternatives considered**: the transport service of the studio: it needs Qt and an event loop; the wait it adds is that
  of MG-3803.

## One part alone

- **Decision**: `part` = all, grid, large, fixtures, render; `large_only` stays and means `large`.
- **Rationale**: a check of one number must not run the whole bench. The old parameter is published and used by MG-1814.

## Merged invocations

- **Decision**: the summary over invocations stays as it is, for cells and engines; the new blocks are those of the last
  invocation, like `edit_latency`.
- **Rationale**: the acceptance asks for the numbers, not for a new statistic.
