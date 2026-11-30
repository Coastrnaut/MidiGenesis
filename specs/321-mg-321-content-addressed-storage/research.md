# Research: MG-321 Content-addressed storage

Sources S372 (Git objects), S373 (Git hash transition), S371 (FIPS 180-4), S369 (SQLite limits).

- Decision: name = MG-320 `contentHash(kind, bytes)`; dedupe by name with byte and kind comparison on every hit.
  Rationale: S372 content addressing; S373 shows collision resistance can erode and that integrity names are not
  authenticity; comparing bytes makes correctness independent of collision resistance. Alternative (trust equal
  names) rejected.
- Decision: re-hash on every read and in a full sweep. Rationale: detect disk/tamper corruption before bytes reach
  the music model (S368 failure classes). Alternative: trust storage (rejected).
- Decision: 64 MiB bound, enforced in the interface and the schema CHECK. Rationale: S369 advises lowering limits for
  untrusted input; Qt Sql cannot call sqlite3_limit. Alternative: SQLite default 1 GB (rejected).
- Decision: Qt-free interface + in-memory reference implementation now; the SQLite implementation in MG-323.
- Simulated collision: an injected test hasher maps all content to one name; no real collision is claimed.
