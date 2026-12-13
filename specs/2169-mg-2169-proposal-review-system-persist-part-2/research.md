# Research

- **R1 Finding**: today `accept` refuses any `--base` that is not the newest version. A proposal made on an older version is
  accepted when `--base` is the newest one: `runMergeAction` merges it three-way. No step compares the chords or sections it was
  made for.
- **R2 Decision**: a flag on the same command. **Alternative**: a new command; rejected, it would be a second way to accept.
- **R3 Decision**: the check runs on the merge staged by `stagePromotion`, before `runMergeAction` stages it again. Both read the
  same newest version; the commit token is the one that was checked.
- **R4 Decision**: conflicts and locks are left to the existing refusals (`ws.merge.conflicts`, `ws.merge.locked`), which name the
  note or lock. The new check runs only on a clean merge.
- **R5 Finding**: `ws.proposal.context_stale` and `ws.proposal.semantic` had no exit code of their own in the command line; they
  get 7, like the other refusals.
