# Engineering resume note: weekly-limit stop (2026-12-11)

The owner accepted running into the weekly usage limit (12-11 ~14:05 "B", ~14:16 "hit the limit now ... make sure all sessions are resumable"). The limit resets Thu 12-17 02:00 EST. Read this note, then `.claude/worktrees/ROSTER.md` (gitignored, on the lead's machine), then continue.

## 1. Main line: gate G-R8-4
- G-R8-4 started ~13:58 EST on main dd8ce6ac6 (fix/g-r8-3 merged). Log: `.claude/worktrees/gate-r8-4.log`; evidence under `.claude/worktrees/main-merge/.autonomy/evidence/MG-1000/<UTC>/`.
- If its record is not on main yet: read the log's last `[ok]/[FAIL]` lines.
  - Passed: record the gated Round 8 ids from that manifest (not MG-1150/1151, which are partial), then `mg_ledger evidence`, `mg_ledger owner-review --write`, `mg_ledger validate`, commit, push, and tell research the gate id and manifest sha (H1).
  - Failed or cut off: re-run on dd8ce6ac6 or the newest main from `.claude/worktrees/main-merge` detached at that commit:
    `cmake -P cmake/msvc_env.cmake -- cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-1000 "-DGATE_WORKTREE=C:/GIT/MidiGenesis/.claude/worktrees/gate" -DGATE_COMMIT=<sha> -DGATE_WAIVER_FILE=docs/lab/engineering/gates/g-r8-1-waiver.json -P cmake/gate.cmake`
- Then check that windows-ci, linux-ci and macos-ci are green on the gated sha (`gh run list --branch main`).

## 2. Build agents (local commits only, never pushed; remote branch cap 10)
| Slot | Branch | Work | Next |
|---|---|---|---|
| slot-3 | feat/mg-1204-serial-parallel, feat/mg-1200-catalog-pool | MG-1204 serial tests to parallel; MG-1200 catalog pool | merge main, finish proofs, converge, report |
| slot-2 | feat/mg-1127-1133-gen | S1 MG-1127/1133 | targeted suites, converge |
| slot-1 | feat/mg-1079-1134-s2 | S2 MG-1079 amendment 003, MG-1150/1151 (MG-1134 implement waits on MG-1127) | regressions, converge |
| main checkout | feat/mg-1143-1163-s3 | S3 MG-1143..1163 (MG-1155 T015 open) | triage, converge |
Resume each by SendMessage to the agent id in ROSTER.md. If an id is gone, start a fresh agent on that slot and branch: `git status` and `git log -3` in the slot first, and never leave a merge open. Merge ready groups into main from the local refs, then run one batch gate.

## 3. Reader lane (idea inventory, steer.md §11)
- Pushed branch `inv/eng-readers` holds every sealed engineering receipt (readers A, B, C, D, F, G folded in) and the fixed slice manifests in `docs/lab/engineering/idea-inventory/reader-receipts/manifests/`:
  - reread-01..15: the 668 engineering round-plan paths, ~0.8 MB each;
  - part1-rest-16, -17 (feature-evidence.md) and -18 (steer.md outside §11.6/§11.7).
- Each slice reader works on local branch `inv/eng-rr-NN` with checkpoint commits (`checkpoint: <last path fully read>`). Reader E (eng-support + public docs) is on `inv/eng-reader-e`.
- Restart: for each manifest, compare its paths with the receipt rows on `inv/eng-rr-NN`. A path without a full receipt row is unread; a half-read file restarts from line 1 (feature-evidence.md and steer.md resume from their checkpoint line). Brief: re-create from the rules in steer.md §11 (blinding: never codex-wave-*.tsv, §11.6/§11.7, "Codex checkpoint" sections; holdout.json "not read: holdout boundary").
- Fold each finished `inv/eng-rr-NN` into `inv/eng-readers`, push, and send the PM the sha.

## 4. Research's §163 table
- The per-key billed/booked table for keys 3, 4 and 5 and the share (research §167(b)/§163, §0.1 facts) is owed to research if it was not sent before the stop.

## 5. Standing checks after restart
- Heartbeat, usage pacing, remote branch count of 10 or fewer, the macos.md channel, and `out-autocommit.sh` backup loop (bi19vugpz; restart if it is not running).
- Quiet window: qw-arm3 waits for Sat 12-12 00:00 EST. If the stop covers Saturday, research decides how the quiet entries are re-run.

## Update 2026-12-11 ~14:55 EST (reboot planned at the limit)
- G-R8-4 (dd8ce6ac6) failed only governance.no_round_wording: CLAUDE.md had 46 lines against an allowance of 45. Fixed in 18b137381, which raises the ratchet to 46 for the owner-directed two-lanes rule.
- **G-R8-5 runs on 18b137381** (log `.claude/worktrees/gate-r8-5.log`). If it has not finished when the reboot happens, rerun it on the same sha after restart with the command in section 1 (`-DGATE_COMMIT=18b137381`). If it passed, record it as section 1 says.
- CI on dd8ce6ac6 is red:
  - windows: build.core_only nested configure fails, plus r8_oracle_isolation;
  - linux: no_round_wording, test_audit_complete, and an apt 403 from packages.microsoft.com;
  - both: EBR-007.
  A fix agent works on local branch fix/ci-dd8ce6ac6, which is not pushed. Merge it when its report is in, then run the next gate.
- The reader lane is COMPLETE: inv/eng-readers 9534301b0 covers all 668 re-read paths, slices 16-27, and 1128 idea rows. Nothing is left to read for engineering, apart from 9 binaries recorded "binary: not read".
- The §163 per-key table for keys 1-5 was sent to research (C:/GIT/MidiGenesis-tmp/s163-per-key-table.md); research has started its closeout fill.

## Update 2026-12-11 ~15:10 EST (review work moved off main)
- The owner said "is all this review work off main? i dont want a bunch of extra artifacts and files on main to cleanup again", then "as recommended".
- All review material now lives on branch **review/discovery**: the dialogue, the channel and both idea-inventory folders. Main 485b9585b removed them.
- Engineering's receipts (inv/eng-readers) are folded here. The remote inv/eng-readers is deleted.
- **Never merge review/discovery, inv/eng-* or anything under idea-inventory into main.** Fold future receipts and post channel entries on review/discovery only.

## Update ~15:20 EST: direct-read rule (§11.7.35-39 on review/discovery)
- A match against another source never closes a file: no "repeats fields already read in X", sampled records, or template or field views. Only direct reads of lines 1..end count.
- One reader audits every engineering receipt on review/discovery for such methods, lists the hits in reader-receipts/claude-direct-read-exceptions.tsv, and re-reads those files directly. Slices 20-27 are already fixed.
- The audit started before the stop (branch inv/eng-rr-audit). If it is unfinished at restart, rerun it from that branch's last checkpoint.

## Update ~15:30 EST: ledger crosswalk (§11.7.40/41)
- Every raw finding is keyed by path, lines and reader id, and maps to exactly one destination:
  - (a) verified coverage: an existing MG item whose scope AND acceptance were checked;
  - (b) proposed: an amendment or a new item, awaiting the owner;
  - (c) no destination yet.
- Superseded, rejected and deferred findings link to the ledger record that holds the decision. An umbrella item with no acceptance leaves the finding open.
- No allocations and no ledger edits.
- Work: claude-ledger-crosswalk-001 (the 12 cases of codex-ledger-crosswalk-001, mutually sealed), then the crosswalk over all 1128 engineering idea rows, on local branch inv/eng-crosswalk with checkpoints. Fold the result into review/discovery.

## Update 15:40 EST: weekly limit reached by the agents
- G-R8-5 (18b137381) passed test-release (2241/2241). core-test-release failed on 1 test: evidence.r8_invariant_map names cli.* tests, which the core-only build does not have.
- Fix eb2fc0b9b on main registers that test in the Qt build only. **G-R8-6 runs on eb2fc0b9b** (log .claude/worktrees/gate-r8-6.log). If it is cut off, rerun it on the same sha. On a pass, record it as section 1 says.
- Agents stopped by the weekly limit, which resets Thu Dec 17 02:00 EST. Resume each with SendMessage (work is saved in its slot or branch):

  | Agent | Work | Where | State |
  |---|---|---|---|
  | aae805793cdebd2f9 | MG-1204/1200 | slot-3 | last f19c3682c |
  | ae9950ab7db049df6 | S1 | slot-2 | 2154c2378 |
  | aebf76de17217d046 | S2 | slot-1 | 08d39e2ca |
  | af769ec09f1a3947d | S3 | feat/mg-1143-1163-s3 | |
  | a269a06341cef8732 | CI fix | fix/ci-dd8ce6ac6 | b5cd0c8aa |
  | a6eccb9dff4449051 | crosswalk part 2 from rr-11 | inv/eng-crosswalk-2 | |

- The governance/docs run on 485b9585b did not run, because the ctest regex was mis-quoted under cmd. Rerun it on main with the regex quoted.

## Update ~16:50 EST: full speed
- The owner said "keep full speed, we'll reset the limit again".
- EBR-007 waiver: docs/lab/engineering/gates/ebr-007-waiver.json, on main at 69bdf1c16. It covers gates and CI until the fresh evidence-build record lands.
- **G-R8-7 runs on 69bdf1c16** with that waiver file (log gate-r8-7.log). If it is cut off, rerun it on the same sha. On a pass, record the Round 8 ids plus S3 (MG-1143/1154/1155/1162/1163).
- The engineering crosswalk is complete: 1131 rows (a 353, b 646, c 132).
- Codex crosswalk agents (resume each with SendMessage; local branches, checkpoint commits):

  | Agent | Waves | Branch | Output |
  |---|---|---|---|
  | a6eccb9dff4449051 | 001-008 | inv/eng-crosswalk-codex | claude-ledger-crosswalk-codex.tsv |
  | a850f7e678a440985 | 009-010 | inv/eng-crosswalk-codex-a | claude-ledger-crosswalk-codex-009-010.tsv |
  | a02fffca1f4e50fab | 011-012 | inv/eng-crosswalk-codex-b | claude-ledger-crosswalk-codex-011-012.tsv |
  | a09e7ad5d6353d978 | 013-014 | inv/eng-crosswalk-codex-c | claude-ledger-crosswalk-codex-013-014.tsv |

- Build agents still run: slot-3 aae805793cdebd2f9, slot-2 ae9950ab7db049df6 and slot-1 aebf76de17217d046.
