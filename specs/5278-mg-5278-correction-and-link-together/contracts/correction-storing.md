# Contract: storing a correction (adds to MG-456's inline-correction.md and MG-363's candidate-store.md)

- `CandidateStoreOptions::alsoInTransaction(tx, recordHash)`: optional. Called once, after the record and its event are written
  and before the commit. If it fails, nothing of that commit is stored and its error is returned. Not called when the candidate
  exists already.
- `requestCorrection`: returns the open request of the same original and instruction, if there is one, and stores nothing then. Open: no
  link names it and no saved revision owns it. The oldest one counts. Its own id and time are returned.
- `storeCorrectionCandidate`: child and link in one commit. A child of the same notes without a link that is a correction (spec,
  Clarifications) gets its link and is returned with `created = false`; `request` is the request that the link names.
  `orch.correction.noop` stays for notes equal to the original and for every other candidate with the same notes.
- No error code is new.
