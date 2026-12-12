# First Round 8 batch gate after the experiments: checklist

Branch: `round8/integ-next` (slot-1). After this the lead fast-forwards `origin/round8/integ` to it. The gate runs only
after the experiments are done (RP-031 stage 2, R-1..R-6, the 40 offline entries, research's verdict that its last
evidence line has ended; CLAUDE.md freeze-transition amendment of 2026-12-09 ~20:45 EST). Gates never touch the frozen
bin-root, the freeze worktree, the reserve-build binary or the MidiGenesis-out run folders.

## 1. Must be true before the gate

- [ ] The experiments are done and research has given its verdict (above). Until then, no merge into main and no full gate.
- [ ] Every branch in section 3 is merged into integ-next or explicitly left out, and integ-next is merged into main
      with one `--no-ff` merge.
- [ ] **Pending ledger move.** The round8/integ pending ledger (MG-1000..MG-1142, 143 records, all `pending`; MG-1135 is a reserved placeholder) moves
      into main's `.autonomy/ledger.json` in the same merge. Main's re-recorded MG-769 is kept (ccb8cb70b rule). Before
      recording, `mg_ledger validate`, `mg_ledger extend --round 8 --check-manifest`, `mg_ledger evidence` and
      `mg_ledger owner-review --write` must all be clean. README status must name 1136 records (143 Round 8).
- [ ] **EBR-007** (`governance.r6_evidence_build_record`, `build_input_after_freeze`) is open. It fails on every Round 8
      line because build inputs changed after the MG-769 freeze. It needs a new evidence build record for the
      post-experiment build, or an owner decision on the rule. Owner: lead plus research (record), owner (rule). It
      blocks the gate under cycle-time rule 6 unless it is resolved first.
- [ ] Known failures in section 4 each have a fix merged or an owner disposition.
- [ ] Every id to be recorded (section 2) has 0 unticked checklist items and 0 open tasks
      (`grep -c "\- \[ \]" specs/<feature>/checklists/*.md` gives 0).
- [ ] The windows, linux and macos CIs are green on the merge commit.

## 2. MG ids the gate will record (pending ledger, state at integ-next 1c5827a5c, after the specs-wave5 merge and the MG-1141/1142 allocation)

- **Ready (85; tasks and checklists all ticked):** MG-1000..1021, 1023..1025, 1028..1038, 1040, 1041, 1043, 1044,
  1046..1057, 1059..1075, 1078, 1080..1083, 1086..1089, 1092, 1093, 1101..1103, 1108, 1110.
- **Spec folder present, open tasks (record only once 0; checklists all ticked):** MG-1022 (15), 1026 (1), 1027 (13),
  1039 (1), 1042 (1), **1045 (T028: its own verify cases for the invalid-output rules, still to build)**, 1058 (12),
  **1076 (11: T001-T011 unticked; T002/T003 are implemented in 78253b9da but not ticked)**, **1077 (T001-T012; through
  analyze, not implemented)**, 1079 (5), 1090 (4; Part B host roundtrip), 1099 (19; narrowed to count and plan, zero
  deletion), 1109 (15), and the Wave 5 specs merged from round8/specs-wave5 d2457b68f (planned, not implemented):
  1112 (15), 1113 (15), 1114 (11), 1115 (9), 1116 (12), 1117 (8), 1118 (8), 1119 (7), 1120 (10), 1121 (11), 1122 (9),
  1123 (17), 1124 (13), 1125 (14), 1126 (12). The governance spec-folder checks accept the shared 1112..1116 folder
  prefixes (gov/docs on 0ee91c357: 441/442, only EBR-007).
- **No spec folder (30), not recorded by this gate:** MG-1084, 1085, 1091, 1094..1098, 1100, 1104..1107, 1111 (album
  route), 1127..1134 (fullsong FS-A/B/C, plan-stage limit, Newcombe method 10, a6 follow-ups), 1135 (reserved for
  steer H2, not allocated), 1136..1138 (E31 b63 P3/P1/P2), 1139 (long-path archive export), 1140 (listening packet),
  1141 (truncated role answers, no silent fallback), 1142 (DAW report checks report not_run). 1136..1142 start after
  research's T6 verdict.
- The record command is `mg_ledger record MG-NNNN <gate manifest> --tests <feature regex>` for each id, from the one
  gate manifest.

## 3. Merges still owed into integ-next

| Branch | Wait for |
|---|---|
| round8/mg-1083bcd-famd | convergence |
| round8/r8-rulings-a5a7 | convergence |
| chore/reserve-share-midi* | the v2 reserve share being final |
| round8/mg-1099-docs-pilot | later doc additions only (spec folder; merged up to 54d52008e) |

Merged since the first draft: the 6 planning branches, r8-positions-a6 (e43339a32), e32-nonfinite (c268946b9, final),
mg-1074-1077-taskpaths (38c3e5d92), specs-wave5 (d2457b68f, merge 5d96a8142), and the living backlog file from chore/r8-living-backlog 49a4e4fcc (the plan stub
and the fold-register deletion were not taken).

## 4. Known failures and owners

The slot-1 full Release run on 5d44e5c5d (+ c75a6cc07) was stopped at 2144/2309 finished. The 165 unrun tests (the
serial tail) are listed in `.claude/worktrees/slot1-r8-unrun.txt` and run as a targeted range on the next checkpoint.
See `.claude/worktrees/slot1-r8-full.log` and `integ-next-report.md`.

| Test | Cause | Owner and disposition |
|---|---|---|
| governance.r6_evidence_build_record | EBR-007: build inputs after the freeze | stays open until a fresh evidence build record exists (owner/PM); not patched in code |
| core.r6_theory_v2_checkers | MG-1050 WIP dc839aae7 dropped `_mg742_oracle_args` | fixed f87fdf48f (deferred registration, Python reference) |
| policy.repo_hygiene | /home/ literals from the MG-1031 group | fixed 8d5f6a5c8 (literals split) |
| mcp.stdio_legacy, mcp.stdio_modern | interop tools.catalog.txt stale after MG-1071 melody.vary | fixed ba89437f2 (goldens_update, class mcp) |
| governance.r8_resources_digests | ia-catalogue pin a480eeb6 stale after the 1074-1077 inventory | fixed in the digest-pin commit before d28220e57 |
| docs.panel_reference, governance/docs.r6_studio_action_audit, governance.r6_cli_parity | MG-1075 File > Import MIDI unmapped | fixed 0ee91c357 (mapped like Open, regenerated) |
| build.core_only | core-only build check (MG-1013) | taken to the gate (B6: agents build no core trees) |

## 4a. Research's s4 facts and the proposed order (proposed, owner/PM to confirm)

- 29 ids have no spec: 20 of the 21 in Wave 5, plus MG-1084 and MG-1085 (research s4, before the 2026-12-10 allocations
  MG-1111 and MG-1127..1134 were added).
- About 10 features are partly built (the open-task list above).
- EBR-007 fails until a fresh evidence build record exists.
- The local round8/integ in slot-6 (463505914) is stale; origin's round8/integ equals integ-next.
- Proposed order: (1) finish the partly built features before specifying Wave 5; (2) merge into main per wave
  through staged gates; (3) start the first main gate with a fresh evidence build record.

## 5. Gate command

From main, with the gate worktree pinned to the merge commit:

```
cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-1000 -DGATE_WORKTREE=ON -DGATE_COMMIT=<merge sha> -P cmake/gate.cmake
```

The default steps are configure, build-release, test-release (`-j 24`), core-configure, core-build-release and
core-test-release. Debug is not built locally, and CI keeps the Debug compile check. One failing test (after the one
rerun) blocks the whole batch.

The historical comparisons (`research.r6_e*`, `research.r7_equiv_*`, `research.r7_runner_slim`) are in the extended
test tier and not in test-release (MG-1014 and MG-1087 amendments/001.md, owner 2026-12-10 18:22 EST). Add
`-DGATE_EXTENDED=ON` to the command above to run them as the step test-extended. Required, with the result logged
(research §116): on the X06 candidate commit before T6; on the final binary's commit before the 400 study's H2 hash;
before the RP-222 reproduction; before the rc.2 tag.
