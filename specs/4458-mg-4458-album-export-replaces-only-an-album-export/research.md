# Research: MG-4458

## R1 Lock
- Decision: one `platform::NamedProcessLock` per parent folder, named `album-<32 hex>` from the canonical parent and the user,
  the same form as MG-1041's `swapLockName` (src/export/bundle_recovery.cpp) but its own prefix, so album exports and bundle
  replaces do not block each other. Bounded wait 10 s, polling 20 ms.
- Rationale: reuses tested code paths; the canonical path gives two spellings of a folder one lock.
- Alternatives: a lock file inside the parent (leaves a file a person may see; rejected); no lock (research AC-3; rejected).

## R2 Leftover names
- Decision: exact match `<T name>` + `.mgold-` or `.mgtmp-` + 16 lower-case hex, nothing else; compared on the file name only.
- Rationale: only names MG-4721 makes; anything similar belongs to the person.

## R3 Put-back
- Decision: only one `.mgold-` and only when it passes MG-4721's FR-013 check; a rename, never a copy; `.mgtmp-` never.
- Rationale: an unchanged export is exactly what was set aside; a changed one is the person's and is left; a `.mgtmp-` may be
  half written.
- Alternatives: pick the newest of several (cannot tell which is the person's latest; rejected).

## R4 Kill test
- Decision: `MG_TEST_ALBUM_EXPORT_MOVE_GATE` pause between the two moves; the test sees `<gate>.waiting` and destroys the
  `mgh::Session`, which kills the child (job object on Windows).
