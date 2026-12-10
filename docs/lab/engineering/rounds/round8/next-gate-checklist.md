# First Round 8 batch gate after the experiments: checklist

Branch: `round8/integ-next` (slot-1). After this the lead fast-forwards `origin/round8/integ` to it. The gate runs only
after the experiments are done (RP-031 stage 2, R-1..R-6, the 40 offline entries, research's verdict that its last
evidence line has ended; CLAUDE.md freeze-transition amendment of 2026-12-09 ~20:45 EST). Gates never touch the frozen
bin-root, the freeze worktree, the reserve-build binary or the MidiGenesis-out run folders.

## 1. Must be true before the gate

- [ ] The experiments are done and research has given its verdict (above). Until then, no merge into main and no full gate.
- [ ] Every branch in section 3 is merged into integ-next or explicitly left out, and integ-next is merged into main
      with one `--no-ff` merge.
- [ ] **Pending ledger move.** The round8/integ pending ledger (MG-1000..MG-1126, 127 records, all `pending`) moves
      into main's `.autonomy/ledger.json` in the same merge. Main's re-recorded MG-769 is kept (ccb8cb70b rule). Before
      recording, `mg_ledger validate`, `mg_ledger extend --round 8 --check-manifest`, `mg_ledger evidence` and
      `mg_ledger owner-review --write` must all be clean. README status must name 1120 records (127 Round 8).
- [ ] **EBR-007** (`governance.r6_evidence_build_record`, `build_input_after_freeze`) is open. It fails on every Round 8
      line because build inputs changed after the MG-769 freeze. It needs a new evidence build record for the
      post-experiment build, or an owner decision on the rule. Owner: lead plus research (record), owner (rule). It
      blocks the gate under cycle-time rule 6 unless it is resolved first.
- [ ] Known failures in section 4 each have a fix merged or an owner disposition.
- [ ] Every id to be recorded (section 2) has 0 unticked checklist items and 0 open tasks
      (`grep -c "\- \[ \]" specs/<feature>/checklists/*.md` gives 0).
- [ ] The windows, linux and macos CIs are green on the merge commit.

## 2. MG ids the gate will record (pending ledger, state at integ-next)

- **Ready (83; tasks and checklists all ticked):** MG-1000..1021, 1023..1025, 1028..1038, 1040, 1041, 1043..1057,
  1059..1073, 1078, 1080..1083, 1086..1089, 1092, 1093, 1101, 1102, 1108, 1110.
- **Spec folder present, open tasks (record only once 0):** MG-1022 (15), 1026 (1), 1027 (13), 1039 (1), 1042 (1),
  1058 (12), 1079 (5), 1090 (4), 1103 (7), 1109 (15), and 1099 (19; narrowed to count and plan, zero deletion).
- **Not started on this line (not recorded by this gate):** MG-1074..1077 (branch in progress), 1084, 1085, 1091,
  1094..1098, 1100, 1104..1107, 1111 (album route), 1112..1126 (MG-1099 split; E/E2 wait for X06).
- The record command is `mg_ledger record MG-NNNN <gate manifest> --tests <feature regex>` for each id, from the one
  gate manifest.

## 3. Merges still owed into integ-next

| Branch | Wait for |
|---|---|
| round8/e32-nonfinite | its agent's convergence (merged once at b74ae0e9b; the later commits are still owed) |
| round8/mg-1074-1077-taskpaths | convergence |
| round8/mg-1083bcd-famd | convergence |
| round8/r8-positions-a6 | convergence |
| round8/r8-rulings-a5a7 | convergence |
| chore/reserve-share-midi* | the v2 reserve share being final |
| round8/mg-1099-docs-pilot | the doc agent's later additions (spec folder only; merged up to 54d52008e) |

## 4. Known failures and owners

See `integ-next-report.md` for the full list and the slot-1 full run (`.claude/worktrees/slot1-r8-full.log`).

| Test | Cause | Owner and disposition |
|---|---|---|
| governance.r6_evidence_build_record | EBR-007, build inputs after the freeze | owner decision or new evidence build record; open |

## 5. Gate command

From main, with the gate worktree pinned to the merge commit:

```
cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-1000 -DGATE_WORKTREE=ON -DGATE_COMMIT=<merge sha> -P cmake/gate.cmake
```

The default steps are configure, build-release, test-release (`-j 24`), core-configure, core-build-release and
core-test-release. Debug is not built locally, and CI keeps the Debug compile check. One failing test (after the one
rerun) blocks the whole batch.
