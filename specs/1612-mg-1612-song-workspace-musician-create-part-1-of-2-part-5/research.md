# Research: Branch from a favourite without stopping playback

- Decision: favourites are named versions; the branch is made by `createBranchFromVersion` (MG-381). Rationale: existing,
  verified path that writes only a branch record and event.
- Decision: the active branch is session view state passed in by the caller; the playback state is taken as a read-only
  reference. Rationale: the action cannot change playback by construction; the test compares the full transport snapshot
  and event log before and after.
- Alternative: switching the studio document to the new branch and reloading playback (rejected by the AC).
