# Research: MG-1452

- Decision: the candidate is a version on its own draft branch started at the origin. Rationale: the service already
  creates a branch at any version and commits on it with every lock and base check; the existing promotion takes it
  from there. Alternatives: an MG-363 candidate record with a note patch (rejected: a note patch cannot carry
  controllers or tempo, which the acceptance counts).
- Decision: compare the file with the origin's own MIDI export read back by the same reader. Rationale: names, roles and
  articulations a MIDI file cannot hold are then never counted (same as MG-1392's unchanged check). Alternative:
  compare with the stored score directly (rejected: every non-MIDI field would count as a difference).
- Decision: the origin comes from the caller, else from `<stem>.manifest.json` (MG-510 member `revision`). Rationale:
  that manifest is the product's record of which version a file was exported from. Alternative: a marker inside the
  MIDI file (rejected: DAWs drop unknown meta events).
- Decision: an origin with locks is refused. Rationale: MG-1392 refuses for the same reason; a file holds no locks.
