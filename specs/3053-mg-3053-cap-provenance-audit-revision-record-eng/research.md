# Research: MG-3053

## R1 Where to store the values
- Decision: in the `revision.committed` event payload under one key `recall`, written in the commit transaction.
- Rationale: the same pattern as MG-1236 `plan_origin` and MG-2887 `draft_source`; no migration; existing payloads are
  untouched; the reader already rejects unknown keys, so the key must be added to the reader's key set.
- Alternatives: new columns on the revision row (schema migration, song file change): rejected as larger and not needed;
  the input text inline in the payload: rejected at implement time, an event payload is capped at 16 KiB while the
  input may be 1 MiB; the text goes in a `draft` blob of the same transaction and the payload names its content hash,
  which every verified blob read checks (a changed byte fails the read).

## R2 Digest content and order
- Decision: SHA-256 (hex) over a text with one header line `ppq=<n>` and, per track in score order, a line
  `track <index> ch=<channel> prog=<program>`, followed by the track's notes sorted by (start, pitch, duration,
  velocity), one line `<start> <duration> <pitch> <velocity>` each; lines end with LF.
- Rationale: covers what is played (FR-004); excludes ids, names, locks and controllers; sorting makes it independent
  of note storage order.
- Alternatives: the existing score hash: rejected, it covers ids and names (byte identity, not played identity).

## R3 Limits
- Decision: source identity 1..128 bytes, no control characters (below 0x20 or 0x7F); input 1..1 MiB (1048576 bytes).
- Rationale: portable label; the plan compiler's own draft limit is below 1 MiB, so a real compile never meets it.

## R4 Two-version compiles
- Decision: only the first (compiled) version of a plan that declares locks carries the recall; the lock-change
  version is kind `lock_change` and must not.
