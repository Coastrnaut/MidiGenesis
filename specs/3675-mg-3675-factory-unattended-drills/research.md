# Research: MG-3675

- **Stale claim**: Decision: atomic rename of the stale claim to a runner-unique name, then create. Rationale: only one
  rename of a path succeeds on NTFS and POSIX; remove-then-create lets two runners both win. Alternatives: OS file locks
  (LockFileEx/flock) rejected: not reliable on network folders and harder to inspect.
- **Ownership epoch**: Decision: integer in runner.lock, raised on every take; read back after write. Rationale: a pid
  alone can be reused; the epoch makes a superseded runner detectable at every step.
- **Usage freshness**: Decision: per-send sequence number (count of started sends) instead of whole-second times
  (slot-3 finding). Alternative: sub-second times rejected: clocks of reader and runner differ and a same-instant send
  can still race.
- **Consent age**: Decision: 24 h default, 1-168 h option. Rationale: one working day of unattended runs.
- **Recovery**: Decision: new recovery.json plus event. Rationale: attempt records stay append-only provenance.
- **Quiet windows**: Decision: explicit folder only (--quiet-dir or MG_BUILD_TOKEN_DIR); the product never guesses a
  repository layout. EST stamps match the owner's time rule.
