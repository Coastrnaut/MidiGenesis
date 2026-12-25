# Research: MG-4616

- Decision: reuse `appendSongRecord`. Rationale: same file, same line and same failure code as the studio window; no new format.
  Alternative: a CLI-only log (rejected: two record shapes for one fact).
- Decision: the consent store's folder. Rationale: the command already resolves it, tests already point it at a scratch file, and it is
  the person's settings folder. Alternative: wait for MG-4617's rule (rejected: leaves the lost record open meanwhile).
