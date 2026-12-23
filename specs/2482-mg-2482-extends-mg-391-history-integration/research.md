# Research: MG-2482

## R1 Where the rejected mark lives
- Decision: the fold of `candidate.rejected` / `candidate.reinstated` events (MG-509), read by `candidateDisposition`.
- Rationale: it is the only record of the person's rejection; it is not a decision row, so cleanup is not pinned.
- Alternatives: proposal status Rejected (orchestration proposals, different concept), rejected.

## R2 Does an archive keep the rejection?
- Decision: yes; exports exclude only transcript tables (`workspaceExportExclusions`), so events travel. The test proves it.
- Alternatives: re-reject after import (would hide a loss), rejected.

## R3 What is "the same history" after a refresh?
- Decision: manifest JSON byte for byte, branch heads, names, diffs by every listed change, search results as ordered
  sequence lists (spec Clarifications).
- Rationale: the manifest is MG-391's description and already excludes events, so it is equal across export and import
  too.

## R4 Planted controls
- Decision: (a) disposition fold ignores records; (b) index extend skips new versions. Each makes exactly one case fail.
- Alternatives: deleting the branch on reject (also caught, larger change), rejected as planted control.
