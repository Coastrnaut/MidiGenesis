# P2 protocol check and key-5 release record (RP-205, CR-25)

Research doc-only record, 2026-12-10 ~18:40 EST (times EST, plain `date`). Spec: `specs/rp-205-p2-protocol-key-5/`.
Outcome-blind: no O, P5, P2 or frozen-ring run folder, index, cells file or run-log result field was opened; the
rulings file of 2026-12-10 was not read (rulings are cited only as the lead's committed protocol cites them); no holdout
path was touched. No build, binary, token, ctest, send, key or ledger action. Lead files were hashed and only summary
lines quoted. Brief files were hashed, not read.

Sources: CR-25 (steer.md at 93335f23b: "P2 protocol + GO; key-5 release facts", evidence "protocol; §84 four facts",
predecessors "O, P5, P2 end", blocks "P2 send; frozen key-5 send"); steer.md 844e3741f §2 lane rules; CLAUDE.md
per-lane key rule (owner 2026-12-10 14:58 EST, ee7e0877d); b109 §4 (the four facts); RP-204 `lanes/p5-check.md`.

# Part A: P2 protocol check

## A1. Protocol of record (lead-owned; cited, not copied)

| Item | Value | Match |
|---|---|---|
| Protocol | `docs/lab/engineering/runs/p2-protocol.md`, main c58e70a8d (18:33:22 EST), blob sha256 8472403c91382e9db7896ea8d4e1db2b59691dddecc02e68e4b139b62b5ce977 | = lead tmp copy |
| Deviation item | 58 | named by protocol and commit |
| Order file | `docs/lab/engineering/runs/p2-order.txt`, sha256 f419985b6f113cf1711ecae8d91d8af2b2bf0a47bc1eca9255e29326d02d4f71; 150 rows + header (75 pairs, seed 1) | = protocol's stated sha = tmp |
| Brief batches | `C:/GIT/MidiGenesis-tmp/briefs-iso/p2-batch-01.txt` f896d075...10c2, `-02` ed2b1ef9...ab79, `-03` 35b757fe...a475 | = protocol's stated shas (hashed by research, not read) |

## A2. Alloc row vs committed protocol (the committed protocol governs)

| Item | Alloc row (alloc-research.md, RP-205) | Protocol | Owner words the protocol quotes |
|---|---|---|---|
| Size | about 50 new-brief pairs | 75 pairs (batches 01-03, 25 briefs each) | PM session 17:38 (relayed): "Yes, run batch 03" |
| Money | cap 60 | line 90.00 USD over S0 (60.00 + batch 03) | as above, and ~13:51 "P1+P2+P3 (Rec.)" for the 60 |
| Funds rule | not stated | P1's rule: ROOM = S0 + 90.00 − S, C = S + min(W, ROOM), send only while ROOM ≥ 2.00 | lead session "~18:40": "Yes, P1's rule (Recommended)" |
| Kind | exploratory | "O-ext, added after O started", exploratory, not evidence | ~13:51 |
| Order | after O and P5 | O (ENDED 15:51:05), then P5, then P2; first send after P5's ENDED mark | PM 17:41 (relayed): "GO on P5, then P2 (Rec.)" |

**Discrepancy (for the lead, handoff H1):** the protocol quotes the funds-rule approval as lead session "~18:40", but
the commit that contains it is timed 18:33:22, and its subject cites "owner PM session 18:22 'Use P1's $2 rule'; lead
session 'Yes, P1's rule'". The quoted time cannot be later than the commit. Research does not judge which time is
right; the lead corrects it by an append-only amendment line.

## A3. Lane rules in the protocol text

| Rule | Protocol section | Present |
|---|---|---|
| Key 5 only, P2's last key; spend refusal stops the lane, no key switch; zero-call refused cell reruns only as the same cell (attempt 2) on a later approved key | Build, key, stream | yes |
| 429 operational, never a spend refusal or switch; wait 60 s, redo from dry run, at most 3 times | Build, key, stream | yes |
| Uncertain or dispatched-without-result: never resent, stops the lane | Build, key, stream | yes |
| One writer: no other process from the O binary; S read before and after every row; own log and booking line | Build, key, stream | yes |
| First send only after P5's ENDED mark, S0 = P5's final S (p2-chain-wait.sh waits for `midi-production/P5/ENDED`) | Order; Concurrency | yes |
| One row at a time; PAUSE markers `C:/GIT/MidiGenesis-out/PAUSE` and `O-ext/PAUSE` checked at every row boundary; pauses in the quiet window; no row after Sat 12-12 22:30 EST | Concurrency, windows | yes |
| Commands exactly protocol O's (o-run.sh COMMON + arm option); `fullsong --dry-run` and `--mock` never probes | Arms and commands | yes |
| Reported apart from O, never pooled into O's primary; one labelled pooled sensitivity row on complete pairs only | Label | yes |
| Censored rows (cap stop) never rerun, reported as censored, not arm failures; incomplete pairs excluded from descriptives | Line and funds rule | yes |
| Tail alarm: a row over 6.00 pauses until research writes `P2-GO-<brief>-s<seed>-<arm>` | Line and funds rule | yes |
| End: "P2 ENDED" with S0, final S, spend vs 90.00, complete/incomplete pair counts; reconciliation line for §84 | Concurrency, windows, outputs | yes |
| Brief no-overlap check (0 of 375, 0 duplicates); holdout never read | Briefs and order | yes (as the protocol states; research did not repeat it) |

## A4. Driver and no-send test (lead files in `C:/GIT/MidiGenesis-tmp/`)

| File | mtime (EST) | sha256 |
|---|---|---|
| p2-run.sh (driver) | 18:25:13 | c63e14ec5c3532ab4a4c98994d609de93bca94adac3f89cf64420fcabb5133c3 |
| p2-run-test.sh (no-send test) | 18:21:55 | a2aaa417f896778cf4a6ae7bc49d0590dd25b79089340987322c130c1fcfd7dd |
| p2-chain-wait.sh | 18:22:16 | 79edf304712e8986cc3333c09659fcfad786d989a8c7b2d8cb08506b8c3fcf45 |
| p2-chain-wait-test.sh | 18:22:22 | 8e25401127ade9a04ea0dd588a868736c47e40260d8bbd242e46e4cef6fa1866 |
| k5-p2-test.out (test log) | 18:27:19 | 10acc01f25c0e1b88eebd487f1ee2c91a88b48aa3608ed46f267c2fc1fe25d6b |

Summary line: "TOTAL: 32 passed, 0 failed"; 0 FAIL lines. The log is newer than the driver and the test script.
No log for `p2-chain-wait-test.sh` was found by name (handoff H2).

## A5. P2 GO conditions

| Id | Condition | Verdict | Unblocks on |
|---|---|---|---|
| P-G1 | Protocol committed on main with sha | met (c58e70a8d) | - |
| P-G2 | Protocol commit precedes P2's first send | open: P2 waits on P5's ENDED mark; first send not yet reported | lead's first-send report |
| P-G3 | GO basis | per the protocol: standing GO once P5's ENDED mark is logged (research §109, as the protocol cites it) | - |
| P-G4 | Passing no-send test on the current driver | met for driver c63e14ec at 18:25:13 (log 18:27:19, 32/0); any later driver change voids it | lead names the log for GO (H2) |
| P-G5 | Label exploratory, not evidence; never pooled into O's primary | met | - |
| P-G6 | Owner-word times consistent | open: "~18:40" vs commit 18:33:22 (A2) | lead amendment line (H1) |

# Part B: key-5 release record

Rule (steer.md 844e3741f §2): "Key 5 is released to the frozen ring only after O, P5 **and** P2 have ended and been
reconciled, with research's four facts (§84)." Lead reports, research confirms; the lead's fence lift (F2) comes before
this record; no frozen-ring send on key 5 before the record time.

**Reconciled** = the lead has logged the lane's ENDED mark and its reconciliation line (S0, final S, spend against
its line) and reported both to research.

| Fact | Text (b109 §4) | Source (lead's report) | Time (EST) | Verdict |
|---|---|---|---|---|
| F1 | O ENDED and reconciled, P5 and P2 ended and reconciled, no process on the optimised stream | O: ENDED 15:51:05 as quoted by the P5 and P2 protocols; O reconciliation line: {lead}; P5 ENDED + reconciliation: {lead}; P2 ENDED + reconciliation: {lead}; process check: {lead} | {..} | open |
| F2 | Key-5 `--fence-main` lifted by one logged command with before/after lines | {lead: command, rc, before line, after line} | {..} | open |
| F3 | Both ledgers' key-5 totals side by side, no double count | {lead: optimised-ledger key-5 total, main-ledger key-5 total, note} | {..} | open |
| F4 | Frozen no-send dry run shows key 5 selectable and the run lock free (never `fullsong --dry-run` or `--mock`) | {lead: command, binary sha, output line} | {..} | open |

| Field | Value |
|---|---|
| Record time | {set when F1..F4 are all met} |
| Frozen-ring key-5 sends before the record time (lead's per-send key report) | {lead} (acceptance 0; any send before it is a "violation" for the lead and the owner) |
| **Overall** | **not released** (0 of 4 facts sourced, 2026-12-10 ~18:40 EST) |
