# Data Model: MG-2549

## TransportSnapshot (extended)
- `contentEnd` (double seconds): end of the last audible note of the loaded material; equals `duration` when the
  claimer gives none (negative or non-finite argument); clamped to [0, duration].

## TransportEvent (extended)
- `releaseTail` (bool): position > the owner's contentEnd at the time of the entry (strictly after).

## TransportState::claim
`claim(owner, label, contentKey, durationSeconds, contentEndSeconds = -1)`. Before replacing the snapshot it logs, for
the previous owner, "stopped" (when not stopped) and "preempted" (different owner) with the current position and the
release-tail mark. Errors unchanged.
