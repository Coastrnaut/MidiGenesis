# RP-207 handoff to the lead (process facts; research edits no lead file)

Written 2026-12-10 ~20:25 EST from `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`.

| Id | Ask | Why |
|---|---|---|
| H1 | For each lane (RR-1..RR-5, T1b L1-L6, P3, O, P5, P2) send its ENDED reference (log path:line and time EST) when it ends | FR-007; a section is filled only after it |
| H2 | Send the process facts for each b134 field of that lane (values, or "unknown" with reason), citing your log path:line; billed from wire logs and booked beside it | FR-003, FR-007 |
| H3 | Confirm the protocol O sha (febea772...) and the P5 protocol path and sha; both are outside the repository | Protocols table |
| H4 | Research lead: commit `docs/lab/research-review-audit/lanes/p1-scale-reference-fields.md` before any P1 number is cited, and send the sha | FR-005, FR-006, SC-005; T008 |
| H5 | State any share-vs-ring gap per lane as "unreconciled, under review" until the reconciliation line exists | b134 §0 |

## Closeout fill trace (fill-runbook.md, 2026-12-11)

Filler: research fill agent (research/paper worktree), working from `docs/lab/research-review-audit/lanes/fill-runbook.md`
(commit 88f8a140a, sha256 5844b535eff7ec42604240dd1b6e204a5ca200d8837c78803ffb8da5b5899755). Out-repo commit for every
released file cited below: MidiGenesis-out 25b6248625f9d0e9ff1cd965a92186b25fce9f55 (main working tree).

### Step 0 and P1: waiting steps, pins and exposure (written 2026-12-11 14:40 EST, before any value file was opened)

Waiting steps (§1.8; git hash and commit time only):

| Step | File | Commit | Time EST | Counts (before Fri 06:00 EST) |
|---|---|---|---|---|
| 1 | `rp-031/fill-record-deviation-003.md` | 4e0797f13 | 2026-12-11 00:09 | yes |
| 2-5 | `lanes/waiting-steps-2-5.md` | cd9f4eb30 | 2026-12-11 00:13 | yes |
| 2-5 | `lanes/waiting-steps-lead-confirmations.md` | cd9f4eb30 | 2026-12-11 00:13 | yes |

P1 pins (sha256 of the blob bytes, `git show <commit>:<path> | sha256sum`; all equal to the expected value, no S2):

| Item | Commit | sha256 | Expected | Result |
|---|---|---|---|---|
| `lanes/exploratory-closeouts.md` | 9aeddb55b (= HEAD blob) | 20a18cc9cb68267c1b2664a47fd16fa2faab9816403c5ca4bb0b16598b54950d | 20a18cc9... | match; `{` per section 48, 25, 10, 9, 16 |
| `lanes/exploratory-closeouts-deviation-001.md` | 13aa29726 | 009227f4e1b5e9f42bb2f8f26275bd5d5e924bf7616d833ef4e7e5d75d8b1c3a | 009227f4... | match |
| `lanes/exploratory-closeouts-deviation-002.md` | 876b904e3 | 3b188e0a7c15de33266872e90d843ab854d9e0a350efae76e65fb06a9a45dfeb | 3b188e0a... | match |
| `lanes/exploratory-closeouts-deviation-003.md` | 4e3dfd1b4 | 4e30c830cf99fed80f16cf9cecf9016c51fe68ee289c31d430a817702f2a00f6 | 4e30c830... | match |
| `docs/lab/paper/v2/rc1-operational-rules.md` | c92a59d0b | 322db9572b267b715b1dc61d52f78ccf12c185405058be7a1a34dd5fe814c715 | (no prior pin) | pinned here |
| `tests/tools/real_validation.cpp` | 3190b5597 | dae6b9f5c9333df3c9140f1316360c64088efadf93bf7ce8b9c825c97818f140 | dae6b9f5... | match |
| `agents-1210b/b95/rr-plan.md` | 33f95d6d3 | 06239836731e6225ebe3ab0dc75f98fd48a0b82198b096323c0bcf2db9128f5b | step 3 | match |
| `agents-1210b/b31/paired_analysis.py` | ca9194e93 | 95e57cafe52f4047a60b1eb1ad93dbfabc8171d1ac091e6312b847c2bef801a3 | step 3 | match |
| `agents-1210b/b45/rr_samples.py` | 8bc2ce7b4 | 0bd4e3cb4d54886d04ca1bf2aa43518004a96baa49148ec08ab2309c1684a836 | step 3 | match |
| `agents-1210b/b95/t1b-plan.md` | 33f95d6d3 | 3471f9552eae60756caf844e95d9973cc8b9e4e38666bae114dd9658b190ab70 | step 3 | match |
| `agents-1210b/b95/o-plan.md` | 33f95d6d3 | 512e4821aaa6a1f10d0a99841c7699bf92e53815d1990294ca69e2884eaf9601 | step 3 | match |

§0.1 lead facts not received (S8: the slots they feed read "unknown (lead: no checkable citation)" unless a cited lead
log line gives the value): binary sha256 and 46/46 re-hash per line; driver and wrapper shas per frozen-ring line;
dry-run W, S and C per line; pause lines; R, N_O, Cmax; contention per O row; run-lock events; P5 retries, role
outcomes, fallback counts and MG-1101 probe; the "Result.json fields" line (so result.json fields outside the step 2
field line, including exit code and truncated role answers, are S5: "unknown (field not named before the fill)").

Exposure (S10), recorded before any value was read: (1) while locating folders the filler listed the MidiGenesis-out
root, which shows a folder name containing "holdout"; nothing under it was opened, listed, hashed or searched, and every
later search pruned it. (2) Before this trace was written the filler opened three result.json files
(`rc1-supp/RR/RR-1a`, `rc1-supp/RR/RR-3-P001`, `midi/O-ext/p01_p2-001_s1_O`) to see their field names and saw their
scalar header fields (command, model, effort, cap, wall_ms, `cells_run_this_process` 60 for RR-1a, `stopped` empty). No
result.json value is used in any slot; the second person re-derives the RR-1a cell count from the checkpoint.

### Lead facts received (shared rule §1.3 form 2: copied word for word)

Received 2026-12-11 ~14:40 EST from the engineering lead through the coordinator: the file
`C:/GIT/MidiGenesis-tmp/s163-per-key-table.md` (sha256 4dd77627dd54e21b6b9ee38383da75c48da67c002d125612f143865d73dbdddf,
written 14:32 EST), with the message "Lane ends: P1 10:39:52, O 15:51:05, P5 18:48:04, P2 23:58:30 (12-10); ring closed
13:13:32 (12-11). Only spend refusal on keys 3-5: P017|34#2 on key 3." Update received ~15:00 EST: "1.843424 = billed −
ledger spent. 1.852401 = wire − (ledger spent + reserved), from P1-run.log:755-771. The 0.008977 between them is the
row-175 orphan: booked at 0.118805, reserved at 0.109828 (deviation-log.md:249). What stays unexplained is the key-ring
gaps: k2 11.906370, k3 1.793488, k4 1.843424, and k5 optimised 4.608128." and "Research's ledger, 368.330323, is
0.590420 above billed + booked. The amount was already present at R-1's end (room.log:10). Mark it unsourced."

Verbatim copy of the lead's §0.1 section (file lines 121-154; "dl:" = `docs/lab/paper/v2/deviation-log.md` on
origin/main; log paths are under `C:/GIT/MidiGenesis-out/`):

> ## §0.1 facts (lane ends, last cells, refusals)
> 
> 1. **P1 (key 4):** ENDED 10:39:52 at the $2 floor. Rows from 190 on are not run (funds), with room 1.314187. Sources: `C:/GIT/MidiGenesis-out/midi-production/P1/P1-run.log:776` and `C:/GIT/MidiGenesis-tmp/k4/p1b7-chain.out:32`. Last cell: row 189 p1-0189, rc 0, charged 1.167924, sent 10:36:10 (P1-run.log:772-773). Record attempt for row 175: r175_p1-0175_s1-a2 (dl:239).
> 2. **O (key 5, optimised):** rows 1..80 END 15:51:05 (`midi/O-run.log:1024`). Last cell: row 80, pair 40, arm O, idm-1 s5 (`midi/O-run.log:1022`).
> 3. **P5 (key 5, optimised):** ENDED 18:48:04 (`midi-production/P5/P5-run.log:27`). Last cell: row 6 main-16 s1 N (P5-run.log:26).
> 4. **P2 (key 5, optimised):** ENDED 23:58:30 (`midi/O-ext/P2-run.log:517`). Last cell: row 150, pair 75, arm Omin, p2-075 s1 (P2-run.log:516).
> 5. **Key-5 release to the frozen ring:** 23:58:59, cap 70.975800 (room.log:639-641).
> 6. **Frozen ring on key 3:**
>    - Last key-3 cell: P3-34 seg1, which ended rc 3 at 09:29:44 (room.log:660).
>    - Key-3 spend refusal: claude-direct-mgl|P017|34 request #2, dispatched 09:29:38.276 and refused 09:29:43.672. 0 tokens, booked 0.193080, not billed. Request id and wire id are at dl:240. The disclosure is room.log:662.
>    - Rerun: P3-34-r2, the last dispatch claude-direct-mgl|P017|34#2, ended rc 0 at 12:19:06 (room.log:715).
> 7. **P3-33:**
>    - The attempt-1 segment ended interrupted. 1 uncertain cell (claude-tools|P023|33) was not resent, and 14 cells were not run (room.log:647; dl:237).
>    - The end step P3-33-e2 ended rc 0 at 12:17:47 (room.log:702). Its last dispatch was claude-tools|P030|33#4, from `rc1-supp/RRX/P3-33-e2/checkpoint.jsonl:97`.
> 8. **P3-34 to P3-36 (key 5):**
>    - P3-34 seg2 ended rc 0 at 09:48:45 (room.log:667).
>    - P3-35 ended rc 0 at 10:39:00 (room.log:682).
>    - P3-36 ended rc 0 at 11:18:39 (room.log:690). Its last dispatch was claude-tools|P030|36#6 (`rc1-supp/RRX/P3-36/checkpoint.jsonl:403`).
>    - The chain ENDED at 11:18:48 (room.log:696).
> 9. **Add-on block:**
>    - It stopped at P3:37 (funds: share) at 12:07:03 (`midi/addon-block.log:4-12`).
>    - T1B:41 ENDED 12:06:59 (addon-block.log:3).
>    - T1B:42 @6 seg3 was stopped by its cap at 13:02:12. It is censored. Its last dispatch was claude-tools|P023|42#1 (`midi/T1b-ext-run.log:89`; `midi/T1b-ext/P42at6/checkpoint.jsonl:209`).
>    - T1B:43-46 were not run: "the study has ended" (`midi/T1b-ext-run.log:90-93`; dl:251).
>    - P3:37 and P3:38 were not run (funds: research share) (dl:250).
> 10. **RND RR-6B (key 5):**
>     - Ran 13:02:41-13:13:32 and ended rc 3, stopped by its cap, nothing resent (room.log:725, :727). It is partially funded.
>     - Last dispatch: claude-tools|P022|57#1 (`rc1-supp/RRX/RR-6B/checkpoint.jsonl:169`).
>     - RR-7C, RR-8D and RR-9C were not run (funds: key-5 room below 2.00) (dl:252).
>     - The ring lane closed at 13:13:32 (`midi/addon-block.log:26`; dl:252).
> 11. **Refusals:**
>     - Key 3: the one credit refusal in item 6.
>     - Key 4: none (dl:249).
>     - Key 5: no provider spend refusal. The ring ended on its ledger key-room cap (RR-6B rc 3), and the optimised lanes' rc 3 rows are model/plan stops (`midi/O-run.log:1024` "rc 3 stops 15"), not spend refusals. The §161 audit found spend refusals only in midi/T2 (key 2) and RRX/P3-34 (dl:240).

Verbatim copy of the lead's per-lane rows used by the closeouts (file lines 13-31 and 62-90):

> | Lane (share) | Wire logs | Results | usage_reported false | Orphan dispatches | Billed | Booked, not billed | Wire total |
> |---|---|---|---|---|---|---|---|
> | T2 attempt-2 rows (reserve) | midi/T2/*-a2 (22 folders; every dispatch at or after 10:56:34) | 561 | 0 | 0 | 17.849000 | 0 | 17.849000 |
> | M6a (engineering) | midi/M6a/* (1) | 22 | 0 | 0 | 0.619196 | 0 | 0.619196 |
> | M6b (engineering) | midi/M6b/* (19) | 408 | 0 | 0 | 12.979696 | 0 | 12.979696 |
> | RR-1a (research) | rc1-supp/RR/RR-1a | 194 | 0 | 0 | 13.263924 | 0 | 13.263924 |
> | RR-1b (research) | rc1-supp/RR/RR-1b | 205 | 0 | 0 | 13.942572 | 0 | 13.942572 |
> | T1b-L2 (engineering) | midi/T1b-L2 | 167 | 0 | 0 | 12.194636 | 0 | 12.194636 |
> | T1b-L3 (engineering) | midi/T1b-L3 | 156 | 0 | 0 | 11.192372 | 0 | 11.192372 |
> | T1b-L4 (engineering) | midi/T1b-L4 | 145 | 0 | 0 | 10.295392 | 0 | 10.295392 |
> | T1b-L5 (engineering) | midi/T1b-L5 | 157 | 0 | 0 | 13.669772 | 0 | 13.669772 |
> | T1b-L6 (engineering) | midi/T1b-L6 | 169 | 0 | 0 | 15.715408 | 0 | 15.715408 |
> | RR-2 (research) | rc1-supp/RR/RR-2 | 120 | 0 | 0 | 5.523324 | 0 | 5.523324 |
> | RR-3 (research) | rc1-supp/RR/RR-3-P001..P030 (30) | 679 | 0 | 0 | 17.056192 | 0 | 17.056192 |
> | RR-4 (research) | rc1-supp/RR/RR-4 | 300 | 0 | 0 | 20.707780 | 0 | 20.707780 |
> | RR-5 (research) | rc1-supp/RR/RR-5-P001..P030 (30) | 654 | 0 | 0 | 16.687636 | 0 | 16.687636 |
> | P3-33 attempt 1 (research) | rc1-supp/RRX/P3-33 | 154 | 0 | 1 (claude-tools\|P023\|33, worst 0.246245) | 10.860316 | 0.246245 | 11.106561 |
> | P3-34 seg1 (research) | rc1-supp/RRX/P3-34-seg1-copy | 110 | 1 (claude-direct-mgl\|P017\|34#2, credit refusal) | 0 | 7.503664 | 0.193080 | 7.696744 |
> | **Key 3 total** | 113 wire logs | **4201** | **1** | **1** | **200.060880** | **0.439325** | **200.500205** |
> ### 5a. Optimised ledger (O, P5, P2), 2026-12-10 12:37:55 to 23:58:30
> 
> | Lane (share) | Wire logs | Results | usage_reported false | Orphan dispatches | Billed | Booked, not billed | Wire total |
> |---|---|---|---|---|---|---|---|
> | O (optimised) | midi/O/* (80) | 1322 | 0 | 0 | 48.677600 | 0 | 48.677600 |
> | P5 (optimised) | midi-production/P5/r* (6) | 118 | 0 | 0 | 3.801628 | 0 | 3.801628 |
> | P2 (optimised) | midi/O-ext/p* (150) | 1859 | 0 | 0 | 76.153100 | 0 | 76.153100 |
> | **5a total** | 236 | **3299** | 0 | 0 | **128.632328** | **0** | **128.632328** |
> 
> - The wire total equals P2's final S, 128.632328 (`midi/O-ext/P2-run.log:517`).
> - **Ledger spent, optimised key 5:** 124.024200, with 0.000000 reserved, at 23:58:58 (room.log:636). Wire minus ledger is 4.608128: **unexplained**. The gap was already 1.290228 at P2's start: ledger 51.189000 spent + 0.184092 reserved vs S 52.479228 (`midi-production/P2/P2-lead.log:2`).
> - **Stale reservations released:** none logged. Reserved was 0.184092 at 18:49:31 and 0.000000 at 23:58:58. The mechanism is not logged.
> 
> ### 5b. Frozen ring on key 5 (main ledger, cap 70.975800 after the 23:58:59 release), 2026-12-11 09:29:54 to 13:13:32
> 
> | Lane (share) | Wire logs | Results | usage_reported false | Orphan dispatches | Billed | Booked, not billed | Wire total |
> |---|---|---|---|---|---|---|---|
> | P3-34 seg2 (research) | rc1-supp/RRX/P3-34 minus P3-34-seg1-copy | 94 | 0 | 0 | 6.799156 | 0 | 6.799156 |
> | P3-35 (research) | rc1-supp/RRX/P3-35 | 211 | 0 | 0 | 14.825568 | 0 | 14.825568 |
> | P3-36 (research) | rc1-supp/RRX/P3-36 | 202 | 0 | 0 | 13.826404 | 0 | 13.826404 |
> | T1b-ext pairs 41 (@6, @12) and 42 (@6, censored) (engineering) | midi/T1b-ext/P41at6, P41at12, P42at6 | 396 | 0 | 0 | 27.879344 | 0 | 27.879344 |
> | P3-33-e2, end step (research) | rc1-supp/RRX/P3-33-e2 | 49 | 0 | 0 | 3.337080 | 0 | 3.337080 |
> | P3-34-r2, P017\|34 rerun (research) | rc1-supp/RRX/P3-34-r2 | 2 | 0 | 0 | 0.150360 | 0 | 0.150360 |
> | RND RR-6B (research; partially funded) | rc1-supp/RRX/RR-6B | 84 | 0 | 0 | 4.035544 | 0 | 4.035544 |
> | **5b total** | 9 wire logs | **1038** | 0 | 0 | **70.853456** | **0** | **70.853456** |
> 
> - **Ledger spent, ring key 5:** 70.853456. That is ring 597.273700 (room.log:726) minus ring 526.420244 at the rollover (room.log:661, :668). It equals the wire total exactly. Every line's ring delta matches its wire figure. T1b-ext: 20.585260 (ring 561.871372 -> 582.456632, room.log:691, :703) + 7.294084 (585.944072 -> 593.238156, room.log:716, :726).
> - Cap 70.975800 (room.log:639). Room at the end is 0.122344 (§169 says "about 0.13").
> - **Stale reservations released / held on ring key 5:** unsourced, because none is logged.

Key-2 row for T1b L1 (file lines 190-193 and 202):

> ### Key 2: 2026-12-09 22:45:40 to 2026-12-10 10:49:22
> 
> | Lane (share) | Wire logs | Results | usage_reported false | Orphans | Billed | Booked, not billed |
> |---|---|---|---|---|---|---|
> | T1b-L1 (engineering) | 1 | 154 | 0 | 0 | 11.492732 | 0 |

Five-key grand total (file lines 214-222, for the record; key-4 open line closed by the ~15:00 update above):

> ## Five-key grand total
> 
> | Key | First send | Last send | Billed | Booked, not billed | Wire total | Ledger spent | Held reservation | Ending refusal |
> |---|---|---|---|---|---|---|---|---|
> | 1 | 12-08 13:23:04 | 12-09 22:36:33 | 135.427732 | 0.325850 | 135.753582 | 135.753128 | 0.130600 | usage-limit HTTP 400, room.log:3, :5 |
> | 2 | 12-09 22:45:40 | 12-10 10:49:22 | 200.080924 | 4.225170 | 204.306094 | 192.399724 | 0.016832 | credit-balance HTTP 400, T2-run.log:16, :116 |
> | 3 | 12-10 10:56:34 | 12-11 09:29:38 | 200.060880 | 0.439325 | 200.500205 | 198.267392 | 0.228164 | credit-balance HTTP 400, room.log:662; dl:240 |
> | 4 | 12-10 14:41:59 | 12-11 10:36:10 | 198.567008 | 0.118805 | 198.685813 | 196.723584 (derived) | 0.109828 | none: $2 floor stop, P1-run.log:776 |
> | 5 | 12-10 12:37:55 | 12-11 13:13:31 | 199.485784 | 0 | 199.485784 | 194.877656 | unsourced | none: ring key-room cap, room.log:725, :727 |
