# W4 slice 07: missing and partly done ideas

Source files: `docs/lab/paper/evidence/literature/C07.json` and `C08.json` at pin f91f77541. Ids R-IDEA-20700..20714.

## Edit contracts (stale check, locks, scope)

- R-IDEA-20700 (partly done): stored task candidates are rebased with a read-dependency check, but direct commits, approvals and scoped regeneration proposals are still refused whenever the branch head moved, so valid disjoint proposals are lost. MG-1059 pending.
- R-IDEA-20704 (partly done): clearing a lock from the command line needs `--allow-lock-override`, but any script or model can pass it and is recorded as the person; there is no person-only confirmation.
- R-IDEA-20706 (partly done): a declared scope is enforced only when a commit declares one; whole-score agent commits without a scope can still change unlocked material outside their task.
- R-IDEA-20707 (missing): no test shows that editing one MGL track-section cell leaves the other cells unchanged, and renaming a track or section changes its notes because streams are keyed by name.

## Merge and recovery

- R-IDEA-20702 (partly done): the semantic merge check exists (MG-745), but draft-branch promotion under interleaved person and agent edits has no test.
- R-IDEA-20703 (partly done): process-kill and simulated write faults are tested (MG-351) and E08 is pending (MG-773); failed fsync, torn writes and power loss on the SQLite save path are not.

## Export fidelity

- R-IDEA-20712 (partly done): MusicXML export reports that velocities are not represented but writes no dynamics marks, so a notation editor shows none.
- R-IDEA-20713 (missing): the MusicXML structure check looks only at tags, measure numbers and durations; no check that note types match durations, bars fill the metre or voices do not overlap.
