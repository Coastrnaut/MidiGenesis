# Research: MG-1083h

## R1 Which oracle can move under D2?
- Decision: the SQLite oracle (conditions a, b, d can hold); the fault oracle stays Python.
- Rationale: (b) is met by pinning the ten migration hashes as constants (they equal the pins in src/workspace/schema.cpp,
  read only by the reviewer, never by the oracle). (c) cannot hold for the fault oracle: its faults are the product's
  statement-hook faults at each SQL statement of one commit; byte-level faults would test torn writes, a different
  property.
- Alternatives: convert the fault oracle with byte-level faults (rejected: not equivalent; would be a new id).

## R2 Why beside, not instead of, the Python oracle?
- Decision: register under a new name and keep the Python oracle until research reviews (slice row).
- Rationale: the Python oracle's independence from Qt's SQLite build is its main value (D2 residual risk).

## R3 Planted inputs
- Decision: schema plant = change the highest schema_migrations sha256 on a copy; corruption plant = 64 bytes 0xFF at
  offset 4096 on a checkpointed copy. Both must fail; each is a registered test.
