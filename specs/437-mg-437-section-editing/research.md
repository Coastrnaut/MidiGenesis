# Research: MG-437 Section editing

## R1 Whole-song time edits (S570)

- **Decision**: Section edits act on all tracks at once, like a DAW's time commands: duplicating inserts a copy of the
  span and pushes later material later; deleting time pulls later material earlier and shortens the song.
- **Rationale**: Ableton Live 12 manual section 6.11 (S570) describes Cut/Paste/Duplicate/Delete Time and Insert Silence
  as acting on every track, with later material moving; time signature markers inside the span are affected too.
- **Alternatives**: per-track section moves (rejected: desynchronises parts); moving only markers (kept as the explicit
  `StayInPlace` policy, analogous to Live's Lock Envelopes option in section 6.1, which keeps automation at the song
  position while clips move).

## R2 Meter inside the affected range

- **Decision**: refuse (`section.meter_varies`) instead of moving meter changes.
- **Rationale**: MidiGenesis meter changes are bar-anchored (MG-011, S481); shifting content by whole bars is exact only
  if those bars have one length. Live moves time signature markers with the span, which can create fragmentary bars that
  MidiGenesis does not support.
- **Alternatives**: move meter changes with sections (deferred: needs a meter-map rewrite and new fixtures).

## R3 Stale preview detection

- **Decision**: SHA-256 fingerprint of the canonical composition JSON; the durable revision replaces it in the MG-327
  bridge.
- **Alternatives**: undo-history depth (rejected: unchanged depth after undo+redo of a different edit).

## R4 Ownership

- **Decision**: by onset bar (a note sounding past its section end still belongs to its section). This matches the
  existing selective regeneration rule (MG-113: onset inside the region).
