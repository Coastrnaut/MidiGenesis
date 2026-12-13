# Closing records: experiments ended by owner declaration (2026-12-12 ~13:20 EST)

Lead reconstruction, read-only. Written 2026-12-12 for research's check under rulings §174 (research/paper 0b52fb5f6,
docs/lab/research-review-audit/rulings-2026-12-10.md:3166).

Nothing was sent, built, tested or run. No binary was run (no real_validation, spend-total, studio or provider command).
No key or credential file was opened. No holdout path was read, listed or hashed; every `find` used a holdout prune.

Abbreviations:
- OUT = `C:/GIT/MidiGenesis-out`, working tree at a25c2e1b9 (backup commit 2026-12-12 12:53 EST).
- TMP = `C:/GIT/MidiGenesis-tmp`.
- dv = `docs/lab/paper/deviations.md` on main 6ffe60140 (items 1-65).
- room.log = `OUT/rc1-supp/room.log`.
- op.log = `OUT/rc1/offline/operator.log`.
- ROSTER = `C:/GIT/MidiGenesis/.claude/worktrees/ROSTER.md`.
- s163 = `TMP/s163-per-key-table.md`, including its keys 1-2 extension.

## 0. What was running at the declaration (13:20 EST, 2026-12-12)

**Nothing.** No lane was running when the owner declared the end.

- **Last paid send:** claude-tools|P021|58 of RND RR-6B, on 2026-12-11. RR-6B ended at 13:13:32. The checkpoint dispatched claude-tools|P022|57#1 at 13:13:31.935 and the cost cap refused it before sending (`OUT/rc1-supp/RRX/RR-6B/checkpoint.jsonl:169-170`).
  - No wire.jsonl under OUT was modified after 2026-12-11 13:15 (pruned find).
  - ROSTER, 12-11 13:13: "No paid lane running/queued".
- **Last offline run:** E39-r3, which ended at 04:56:12 on 2026-12-12. The quiet driver ended and the QUIET marker was removed at 04:56:12 (op.log:154-155).
- **No new line was started** between 12-11 13:13 and 12-12 13:20. On 12-11 at 16:38 the owner said "no, the next study waits", so H1 did not start (ROSTER).

Applying §174 to this:
- No cell was in flight at the declaration, so no cell is censored by the owner end.
- Every lane keeps its own recorded stop.
- The two censored cells in the records come from earlier cap stops: T1b-ext pair 42 at 12-11 13:02:12, and RR-6B at 13:13:32. They keep those records.
- "Not run: owner end 2026-12-12 ~13:20 EST" applies only to queued work that never started and has no other recorded not-run reason. That is listed per lane under "Owner-end not-run" below.

## 1. Per lane

Times are EST. Key mapping follows s163. "Not run (funds)" items keep their own recorded reason; they are not changed to owner end.

### 1a. Paid lanes on the frozen build (3190b5597, binary 379ee276...; research share unless noted)

| Lane | Key | Driver | Stop (EST) | Stop reason as logged | Last finished cell | In flight at stop | Never-started queued cells |
|---|---|---|---|---|---|---|---|
| X38 regen MG-286 / MG-375 / MG-642 (build 17c4a82bd) | 1 (mapping by sum match only, s163) | real_validation regen runs (x38/*/regen-*) | 2026-12-08, last folder regen-20261208T213349Z (MG-375 claude effortmedium tool_use); end time not read | completed under dv items 23-25; MG-286 claude-tools limited to seed 7 (dv 25) | not established per cell | none recorded | MG-286 claude-tools seed 2026: "not regenerated" (dv 25), own reason |
| MG-375 accidental "dry2" run | 1 | `real_validation fullsong --dry-run yes` (no dry mode) | 2026-12-08 ~13:23, stopped by the lead | accidental sends, stopped (dv 25) | n/a | 2 uncertain requests, not resent (dv 25) | n/a (not part of the corpus) |
| RP-031 stage 1 | 1 | room-decision route, `rp031/stage1/04-c-room.log` | 2026-12-09, after C P006 (18:13 decision) | stage 1 done; C P007 onward continued as stage 2 | c-P006 | none | none |
| RP-031 stage 2 | 1 | stage-2 route (TMP rp031-s2*.sh; which copy ran is not verified) | 2026-12-09 22:18:02 | "VAR DONE" (`rp031/stage2/room.log:256`); C2 DONE 21:29:37 | var-a (22:18:02, rc 0) | none | none. c-P011 is a failed C brief, never resent (stage2/attempts.md) |
| R-1 (B2-B4) | 1, then 2 | rv-series wrapper (R-1 driver name not verified) | 2026-12-09 22:54:05 | "R-1 END CHECK CLEAN" (room.log:10); seg1 rc 3 at the key-1 usage-limit refusal 22:36:33, seg2 rc 0 | seg2 end 22:53:02 (90 cells: 64 + 26) | P022 s2, kept as a recorded failure, not resent | none |
| R-2 (A-low, A-high-n6, A-high) | 2 | rv2.sh | 2026-12-09 23:24:26 | "R-2 END CLEAN" (room.log:32) | A-high last cell | none | none |
| R-3 (C3 P001-P030) | 2 | rv2.sh + chain2 | 2026-12-10 00:24:46 | "R3 END CLEAN" (room.log:137). Interim stops at P010 (HTTP 503, not resent; room.log:66) and 00:04 (lead-script false stop, corrected room.log:97) | R3-C3-P030 | none | none |
| R-4 (C-low, C-high) | 2 | rv2.sh | 2026-12-10 04:15:12 | "R-4 END CLEAN; C-low 30/30 C-high 30/30" (room.log:341) | C-high 30/30 | none | none |
| R-5 (D2) | 2 | rv2.sh; D1 rank offline | 2026-12-10 05:59:06 (paid) | "R-5 paid line clean" (room.log:348) | R5-D2 last | none | none |
| R-6 (C4) | 2 | rv2.sh | 2026-12-10 06:23:07 | "R6 END CLEAN" (room.log:398); sentinel research 499.00 at 08:22:19 (room.log:401) | R6-C4 last | none | none |
| RR-1a, RR-1b | 3 | rr.sh / rvr.sh | 13:23:09 (1a) and 14:02:22 (1b), 2026-12-10 | "END CLEAN" (room.log:412, :418) | RR-1b last | none | none |
| RR-2 .. RR-5 | 3 | rr.sh / rvr.sh via rr2-5-chain.sh | 2026-12-10 23:20:33 | "RR-5 END CLEAN"; "RR-2..RR-5 ENDED" (room.log:625, :635) | RR-5-P030 | none | none |
| P3-33 attempt 1 (ring P3) | 3 | rrx4.sh / rvx4.sh via p3b-chain.sh | 2026-12-11 00:30:50 | host reboot (Windows Update); line ended "interrupted" (RRX/P3-33.interrupted; dv 64) | 45 cells finished | claude-tools\|P023\|33: uncertain, not resent; rerun as attempt 2 in P3-33-e2 | the 14 seed-33 cells P024-P030 (both arms) were run at the ring end in P3-33-e2 (dv 64 addendum) |
| P3-34 | 3, then 5 | rrx4 / rvx4 via p3c-chain.sh | 2026-12-11 09:48:49 | "P3-34 END CLEAN" (room.log:670). Seg1 ended rc 3 at 09:29:44 on the key-3 credit refusal (room.log:660, :662) | seg2 last cell | claude-direct-mgl\|P017\|34 #2 refused at 09:29:43 (0 tokens); rerun as attempt 2 in P3-34-r2 | none |
| P3-35 | 5 | rrx4 / rvx4 | 2026-12-11 10:39:08 | "P3-35 END CLEAN" (room.log:685) | last cell of 60 | none | none |
| P3-36 | 5 | rrx4 / rvx4 | 2026-12-11 11:18:39 rc 0; chain ENDED 11:18:48 | END CLEAN (room.log:690, :696; s163 §0.1 item 8) | claude-tools\|P030\|36 (cells.jsonl, 60 records) | none | none |
| P3-33-e2 (end step) | 5 | rrx5 / rvx5 via p3-33-end-wait.sh | 2026-12-11 12:17:47 rc 0 | clean (room.log:702) | claude-tools\|P030\|33 | none | none |
| P3-34-r2 (refused-cell rerun) | 5 | rrx6 / rvx6 via ring-rerun-wait.sh | 2026-12-11 12:19:11 | "P3-34-r2 END CLEAN"; rerun check ok (room.log:715-720) | claude-direct-mgl\|P017\|34 attempt 2 | none | none |
| Add-on block (v3, v4, v5) | 5 | addon-block3.sh, then addon-block4.sh, then addon-block5.sh | 2026-12-11 13:13:32 | "RND RR-6B rc=9 or not clean; block stops" (`OUT/midi/addon-block.log:26`) | see T1b-ext and RND rows | see those rows | P3:37 and P3:38: not run (funds: research share), addon-block.log:4,6 and dv 64 addendum 7. T1B:43-46: not run (funds: the T1b-ext line ended when pair 42 hit its cap), per the dv 64 addendum 7 correction. RR-7C, RR-8D, RR-9C: not run (funds: key-5 room below 2.00), dv 64 addendum 7 "RND end". All keep their own reasons |
| T1b-ext (engineering share; pairs 41-46) | 5 | t1bext-seg2r.sh / t1bext-seg2.sh + mw5.4.sh | 2026-12-11 13:02:12 | "STOP: T1b-X42at6 seg3 rc=3: study stops (no resend)" (`OUT/midi/T1b-ext-run.log:89`) | P41@6 and P41@12 complete. For P42@6, the last finished cell is claude-tools\|P021\|42 (cells.jsonl) | **Pair 42 censored** (counted, excluded, never rerun): claude-tools\|P022\|42 #4 and claude-tools\|P023\|42 #1 were refused before sending (budget.cost; checkpoint :207-210). P42@12 never started | pairs 43-46: not run (funds), own reason as above |
| RND RR-6B (balanced RR round) | 5 | rrx2.sh / rvx.sh, run by addon-block5 | 2026-12-11 13:13:32 | "STOP: RR-6B stopped by its cap: group RND ends; nothing resent" (room.log:727). Binary rc 3, driver 9, block 6 | claude-tools\|P021\|58 (cells.jsonl, 42 records) | **censored** by its cap: claude-tools\|P022\|57 #1 refused before sending (checkpoint :169-170); partially funded, descriptive only | rest of RR-6B, plus RR-7C, RR-8D and RR-9C: not run (funds) |

### 1b. MIDI lane (exploratory, not evidence)

The MIDI lane did run, from 2026-12-09 22:54 to 2026-12-11 10:39.

| Lane | Key | Driver / build | Stop (EST) | Stop reason as logged | Last finished cell | In flight | Never-started queued cells |
|---|---|---|---|---|---|---|---|
| M0 | 2 | mw2, then mw4 (frozen) | 2026-12-09 23:29:35 | "M0 END: songs 2" (`midi/M0-run.log`) | pop-1 s1 | none | none |
| M1 | 2 | mw4 | 2026-12-09 23:51:29 | "M1 PAUSED at song boundary by the lead for R-3"; continued as M1c-1..10 | house-1 s2 | none | none |
| M1c-1 .. M1c-10 | 2 | mw4/mw5 | 2026-12-10 01:24:53 (M1c-10) | "M1c-10 END" | folk-1 s3 | none | none. Rc 3 stops are logged, not resent |
| M2, M3, M4 | 2 | mw5 | M2 07:10:03, M3 08:27:26, M4 09:47:33, all 2026-12-10 | "END" lines. The songs counts are corrected append-only at :09:51 (M3 29 songs, M4 28) | M4 last brief | none | none |
| T1 (T1-s2, T1-s3) | 2 | t1run.sh | 2026-12-10 02:44:48 | "T1-s3 END"; pairs 30/30 | pair 30 | none | none |
| T1b-L1 | 2 | t1brun.sh | 2026-12-10 10:13:30 | "T1b-L1 END" | L1 last | none | none |
| M5a (plan16k) | 3 (frozen ring) | mw6 15023d22 | 2026-12-10 10:13:33 | "STOP: dry run refused" (W 71.41 > cap room 47.00); nothing sent (`midi/M5a-run.log`) | none | none | remaining plan16k briefs: none sent. The config continued as M6a/M6b. No research ruling on the rest of M5a was found (see Gaps) |
| T2 (reserve share, unfrozen 8555d5e46) | 2, then 3 (rows 3-24 as -a2) | t2run.sh, wrapper v6 759b4d30 | 2026-12-10 11:49:52 | "T2 blocks 1..6 END: songs 22, stops 1, reserve spent 23.534042" (`midi/T2-run.log:200`) | row 24 (folk? block 6) | none | **blocks 7-24 (rows 25-96, 72 songs) never started.** No recorded not-run reason was found, so: **not run: owner end 2026-12-12 ~13:20 EST** (see Gaps) |
| M6a, M6b | 3 | m6-after-chain.sh (frozen) | M6a 11:53:06, M6b 12:37:22, both 2026-12-10 | "END" (M6a false-stop note :11:53:54) | M6b idm-1 s8 | none | none |
| T1b-L2 .. L6 | 3 | t1bseg.sh via t1b-l3-l6.sh / chain580 | 2026-12-10 19:41:09 | "T1b-L6 END (3 segments)" (`midi/T1b-run.log:176`) | L6 seg3 | none | none |
| O (O vs O-min, optimised 65bcd68d7) | 5 (optimised ledger) | o-run.sh / o-wrap.sh | 2026-12-10 15:51:05 | "O rows 1..80 END: songs 80, rc 3 stops 15" (`midi/O-run.log:1024`) | row 80, pair 40, arm O, idm-1 s5 | none | none |
| P5 (key-5 cost pilot) | 5 (optimised) | p5-run.sh dd9ba63c | 2026-12-10 18:48:04 | "P5 ENDED: all rows of p5-order.txt done" (`midi-production/P5/P5-run.log:27`) | row 6, main-16 s1 N | none | none |
| P2 (O vs O-min extension) | 5 (optimised) | p2-run.sh via p2-chain-wait.sh | 2026-12-10 23:58:30 | "P2 ENDED: all 150 rows of p2-order.txt done" (`midi/O-ext/P2-run.log:517`) | row 150, pair 75, Omin, p2-075 s1 | none | none |
| P1 / P1-b (p1 stream, 0a05f7f21) | 4 | p1-run.sh, then p1b-run.sh..p1b5-run.sh via p1b5/p1b6/p1b7-chain.sh | 2026-12-11 10:39:52 | "not run (funds): rows from 190 on"; "P1-b ENDED 10:39:52 EST at the $2 floor under P1CAP 200.00" (`midi-production/P1/P1-run.log:774-776`) | row 189, p1-0189 | none. Row 175 attempt 1 (reboot) was rerun as -a2, which is the record attempt (dv 64) | rows p1-0190 onward (sealed batch files in TMP/briefs-iso go up to p1-0300): not run (funds), own reason |

### 1c. Offline lane (RC1 frozen build 3190b5597; 0 USD)

- **Drivers.** The non-quiet entries ran under me2.sh run-all through the offline-run2/3 drivers. The quiet window ran under qw-offline5.sh bf40c12c, armed by qw-arm3.sh.
- **Stop.** The quiet window ended at 04:55:49 on 2026-12-12 ("QUIET WINDOW end: E15 E06 E29 E41 E46 E49 done"). E39-r3 then ran 04:56:08-04:56:12 with rc 0, and qw-offline5 finished at 04:56:12 (op.log:149-155).
- **Last finished entry:** E39-r3, outcome support (op.log:153).
- **In flight at the stop:** none.
- **Never started:** none. All 40 entries have a recorded run or a recorded not_run (section 4). E43 and E63 are not_run, holdout_sealed.

### 1d. Lanes that never started

| Lane | Status | Reason |
|---|---|---|
| H1 ($400 study, study400 prep) | never started; no cell sent | The owner held it on 2026-12-11 at 16:38: "no, the next study waits" (ROSTER). It was still queued and unstarted at the end, so the whole study is **not run: owner end 2026-12-12 ~13:20 EST**, after the owner's 12-11 hold |
| CLI headless lanes (MG-1205..1224; small experiments A1/A2/A3/A5) | never started; no CLI cell found in OUT | Approved 12-11 ~17:25 (CLAUDE.md amendment). Their API part is capped from Jan 1. **Not run: owner end** for any CLI cell meant for the RC1 window. Whether any was queued for this window is not established (see Gaps) |

### Owner-end not-run, in one place

Only these cells get the §174 reason "owner end 2026-12-12 ~13:20 EST":
1. T2 blocks 7-24 (rows 25-96 of t2-order.txt, 72 songs).
2. H1, the whole study.
3. CLI headless cells, if any were queued for this window.

Every other not-run cell keeps its own recorded reason: funds, reboot, holdout_sealed or a registered guard.

## 2. Run inventory (paths relative to OUT)

MANIFEST.sha256 exists only under `x38/` and `evidence/` (pruned find over OUT). No paid lane folder and no rc1 offline folder has one. The offline entries carry `E-NN/manifest.json` plus `bundle-manifest.json` instead.

| Run folder(s) | Entry / line | MANIFEST.sha256 | index.csv |
|---|---|---|---|
| x38/MG-286/regen-* (4) | X38 MG-286 regen (local-llm, local-llm-tools, claude-direct-mgl, claude-tools) | yes, each | yes (songs/x38-mg286/*/songs/index.csv) |
| x38/MG-375/regen-* (6) | X38 MG-375 regen (qwen plan_only/tool_use; claude effortlow/effortmedium x plan_only/tool_use) | yes, each | no |
| x38/MG-642/regen-20261208T185454Z-real-song | X38 MG-642 | yes | no |
| evidence/MG-286, MG-375, MG-642 regen-* | byte-identical copies of x38/ (s163) | yes | as x38 |
| (MidiGenesis repo) out/x38-tools/dry2 | MG-375 accidental run (dv 25) | not checked (outside OUT) | not checked |
| rp031/stage1 (00-*, 01-connect, 02-ab, 03-d, 04-c-P001..P006) | RP-031 stage 1 | no | yes (rp031/stage1/songs/index.csv) |
| rp031/stage2 (b2..b5 ab/d, c-P007..P030, c2-P001..P030, var-a) | RP-031 stage 2 | no | yes (rp031/stage2/songs/index.csv) |
| rc1-supp/R1-B2B4, R1-B2B4-seg1-copy | R-1 | no | shared: rc1-supp/songs/index.csv |
| rc1-supp/R2-A-low, R2-A-high-n6, R2-A-high (+R2-E1-dry-*) | R-2 | no | shared |
| rc1-supp/R3-C3-P001..P030 (30) | R-3 | no | shared |
| rc1-supp/R4-Clow-* (30), R4-Chigh-* (30) (+R4-E1-dry-*) | R-4 | no | shared |
| rc1-supp/R5-D2, R5-D2-rank | R-5 (D2 paid; D1 rank offline) | no | shared |
| rc1-supp/R6-C4-* (15) | R-6 | no | shared |
| rc1-supp/RR/RR-1a (+RR-1a-attempt1-1240), RR-1b, RR-2, RR-3-P001..P030, RR-4, RR-5-P001..P030 (+dry-*) | RR-1..RR-5 | no | shared |
| rc1-supp/RRX/P3-33, P3-33-e2, P3-34 (+P3-34-seg1-copy), P3-34-r2, P3-35, P3-36 (+dry-*, precheck-P3-33) | ring P3 | no | shared |
| rc1-supp/RRX/RR-6B (+dry-RR-6B) | RND | no | shared |
| midi/M0, M1, M1c-1..10, M2, M3, M4 | MIDI M lines (key 2) | no | yes, except M1c-3 (no songs/index.csv) |
| midi/M5a | M5a (nothing sent) | no | no |
| midi/M6a, M6b | M6 | no | yes |
| midi/T1-s2, T1-s3 (+T1-dry, dry2) | T1 | no | yes |
| midi/T1b-L1 .. T1b-L6 | T1b | no | yes |
| midi/T2 (139 subfolders, incl. -a2 attempts) | T2 | no | yes (midi/T2/songs/index.csv) |
| midi/T1b-ext/P41at6, P41at12, P42at6 (+P42at12-dry-seg1) | T1b-ext (add-on) | no | yes, each |
| midi/O (80 rows) | O | no | yes (songs-O, songs-Omin) |
| midi/O-ext (150 rows) | P2 | no | yes (O-ext/index.csv, songs-O, songs-Omin) |
| midi-production/P1 (190 row folders r001..r189 + r175 -a2) | P1 / P1-b | no | yes (P1/index.csv, P1/songs/index.csv) |
| midi-production/P5 (6 rows) | P5 | no | yes (P5/index.csv, songs-N, songs-T) |
| midi-production/P2 | P2 lead log only | no | no |
| rc1/offline/Exx-r2 (37 folders), E15-r3, E15-r4, E39-r3, E32-r3-analysis, E44-r2-analysis; earlier refused folders E03, E04, E08, E15, E15-r2, E17, E31, E32, E52 | offline entries (section 4) | no. The entry folders have E-NN/manifest.json, except E15-r3, E15-r4, E39-r2 (sub-runs only), E39-r3 (top-level manifest.json and result.json) and E51-r2 (no bundle) | only exec2-experiments/E-02, E-03, E-17, E-31, E-32 songs/index.csv |
| reserve-build/* (102204dcb, 854a9d5ec, 8555d5e46, e32/e44 analysis builds, v2-*) | builds, probes, defaults-identity | no | probe folders yes |

**Operator and lane logs:**
- **Offline:** `rc1/offline/operator.log` (155 lines) and `rc1/offline/operator-binary.log` (51).
- **rc1-supp:** `rc1-supp/room.log` (727), `rc1-supp/operator-binary.log`, `rc1-supp/keys-switched.txt`, `rc1-supp/RR/RR-run.log`, `rc1-supp/RR/RR-chain.log`, `rc1-supp/RR-gap-tests.log`.
- **RP-031:** `rp031/stage2/room.log` (256), `rp031/stage1/04-c-room.log`, `rp031/stage*/run-notes.md`, `rp031/stage*/attempts.md`.
- **MIDI (frozen and reserve):** `midi/operator-binary.log`, `midi/M*-run.log`, `midi/T1-run.log`, `midi/T1b-run.log`, `midi/T2-run.log`, `midi/T1b-ext-run.log`, `midi/addon-block.log` (+ .ended, .v5ended).
- **MIDI (optimised and P1):** `midi/O-run.log`, `midi/O-ext/P2-run.log`, `midi/O-ext/P2-chain.log`, `midi-production/P1/P1-run.log` (776), `midi-production/P5/P5-run.log`, `midi-production/P5/P5-lead.log`, `midi-production/P2/P2-lead.log`.
- **Spend share events:** `share-cap-events.jsonl` (top level).

## 3. Spend total

**Sources:**
- s163, which read every wire log with the §163 rule. billed = charged_usd of rows with usage_reported true. Booked, not billed = charged_usd of rows without usage, plus worst_usd of unanswered dispatches.
- Ledger figures from the key_ring events and the lane logs cited in s163, and dv 64 addenda 3-7.
- I re-ran nothing. Every figure below is copied from s163.
- No wire log changed after 2026-12-11 13:15 (pruned find), so the s163 figures (written 12-11 14:32-15:14) are final.

| Key | First send | Last send | Billed | Booked, not billed | Wire total | Ledger spent | Held reservation | Ending |
|---|---|---|---|---|---|---|---|---|
| 1 | 12-08 13:23:04 | 12-09 22:36:33 | 135.427732 | 0.325850 | 135.753582 | 135.753128 | 0.130600 | usage-limit HTTP 400 (room.log:3, :5) |
| 2 | 12-09 22:45:40 | 12-10 10:49:22 | 200.080924 | 4.225170 | 204.306094 | 192.399724 | 0.016832 | credit-balance HTTP 400 (T2-run.log:16, :116) |
| 3 | 12-10 10:56:34 | 12-11 09:29:38 | 200.060880 | 0.439325 | 200.500205 | 198.267392 | 0.228164 | credit-balance HTTP 400 (room.log:662; dv 64 add. 4) |
| 4 | 12-10 14:41:59 | 12-11 10:36:10 | 198.567008 | 0.118805 | 198.685813 | 196.723584 (derived) | 0.109828 | none; P1 $2 floor (P1-run.log:776) |
| 5 | 12-10 12:37:55 | 12-11 13:13:31 | 199.485784 | 0 | 199.485784 | 194.877656 (124.024200 optimised + 70.853456 ring) | unsourced (ring); 0 (optimised) | none; ring key-room cap (room.log:725, :727) |
| **All** | | | **933.622328** | **5.109150** | **938.731478** | **918.021484** | 0.485424 + unsourced | |

**By share (billed, s163 follow-up 2):**

| Share | Billed |
|---|---|
| Research | 366.953688 |
| Engineering | 220.139392 |
| Reserve (T2) | 19.329912 |
| Optimised (O, P5, P2) | 128.632328 |
| P1 | 198.567008 |

The remainder is 0.000000.

**Not included:**
- The opening balance of 91.711733 USD (outside the 1000; CLAUDE.md, memory).
- Local Qwen arms (billed 0).
- The reserve-build v2-evidence probes (own test rings, 0.0304 each; whether they were mocks is unsourced).
- The offline lane (0 USD).

**Unexplained ledger-below-wire gaps (s163):**

| Key / ledger | Gap |
|---|---|
| Key 2 | 11.906370 |
| Key 3 | 1.793488 beyond the explained 0.439325 |
| Key 4 | 1.843424 (billed vs spent) |
| Key 5 optimised | 4.608128 |

Provider usage pages remain the reconciliation source (dv 64 addendum 5).

**Research ledger above wire, 0.590420 USD (source found; added 2026-12-12 by the close-out record, research XC-08 discrepancy 1):** the research ledger was already 0.590420 above the research wire logs before RP-031 stage 1. stage1/00-spend-total.txt has research spent 59.320934, against wire 58.730514 (MG-375 accidental 1.451910 + X38 57.278604). Each later step matches the wire exactly (stage 1 +9.235848). The source is the X38 MG-642 regen run `x38/MG-642/regen-20261208T185454Z-real-song` (key 1, 2026-12-08). Its Claude wire log is named `wire-claude.jsonl` (sha256 e2b9d5dac6f604ea21e547192e5ac2612277da825357132983d6311bbae4cd65; 5 results, all usage_reported, billed 0.590420; summary.json known_cost_usd 0.59042), not `wire.jsonl`, so the s163 and XC-08 walks over `wire.jsonl` did not count it. The byte-identical copy under evidence/MG-642 is the same spend, counted once. So it is neither a stale reservation, a booked-not-billed amount nor a rounding gap: it is billed spend that the wire walk missed. With it, key 1 billed is 136.018152 and wire total 136.344002; all keys billed 934.212748 and wire total 939.321898; research share billed 367.544108 and wire 368.330323, equal to the research ledger's final value (room.log:726). The table above is left as written; research decides which figure the paper reports (§175 ruling 5).

## 4. Offline entries: 40 planned, plus E43 and E63

Source: op.log (line numbers given), dv items 42, 46, 49, 52, 54 and 65, and rulings §38, §95, §98, §157, §171-§173 as cited in op.log and ROSTER.

"Recorded" below means recorded in the operator log under a research ruling. main's `docs/lab/engineering/rounds/round6/results/registry.json` still shows all 42 as not_run (unchanged since 928450b7d, 2026-12-05). The registry and ledger writes are still owed (TMP/exp-record-plan.md).

Research §173 says the selfcheck_failed outcomes on records with check, census or by_construction weights come from a tool-rule mismatch, and those records stand.

| Entry | Folder | Window (EST) | Status | Outcome / result | op.log |
|---|---|---|---|---|---|
| E01 | E01-r2 | 12-10 13:21-13:27 | recorded | selfcheck_failed / support | :71 |
| E02 | E02-r2 | 12-10 11:37-11:43 | recorded | complete / support | :46 |
| E03 | E03-r2 | 12-10 09:13-09:43 | recorded | complete / null | :33 |
| E04 | E04-r2 | 12-11 09:22-09:31 | recorded | complete / support | :110 |
| E05 | E05-r2 | 12-10 12:35-12:37 | recorded | complete / support | :56 |
| E06 (quiet) | E06-r2 | 12-12 03:17-03:41 | recorded | complete / support | :136 |
| E07 | E07-r2 | 12-10 13:35-13:36 | recorded | selfcheck_failed / support | :95 |
| E08 | E08-r2 | 12-10 08:51-09:13 | recorded | complete / support | :31 |
| E09 | E09-r2 | 12-10 13:32-13:35 | recorded | complete / support | :93 |
| E10 | E10-r2 | 12-10 12:41-12:42 | recorded | complete / null | :64 |
| E11 | E11-r2 | 12-10 13:40-13:41 | recorded | selfcheck_failed / support | :99 |
| E13 | E13-r2 | 12-10 13:21 | recorded | complete / not_estimable | :69 |
| E14 | E14-r2 | 12-10 13:29 | recorded | complete / not_estimable | :75 |
| E15 | E15-r3 (12-09 21:44 to 12-10 01:00), E15-r4 (12-12 00:36-03:17) | | **not_run** | Both rc 3 selfcheck_failed with no result.json; zip64 bundle failure (dv 65, §171/§172). No E15-r5. The op.log:133 reason "runner timeout" is wrong and is corrected by dv 65 | :19, :132-133 |
| E17 | E17-r2 | 12-10 11:30-11:37 | recorded | complete / null | :42 |
| E26 | none | | **not_run** | the frozen runner needs live sub-runs over a set that includes sealed entries (§98; dv 54) | :106 |
| E29 (quiet) | E29-r2 | 12-12 03:41-04:13 | recorded | complete / not_estimable | :139 |
| E31 | E31-r2 | 12-10 09:43-09:52 | recorded | complete / not_estimable | :35 |
| E32 | E32-r2 | 12-10 01:00-01:07 | **not_run** | analysis_error (:24). The corrected-build re-analysis E32-r3-analysis gave null; it is post-pin, beside the record (dv 46) | :22-24 |
| E34 | E34-r2 | 12-10 13:32 | recorded | selfcheck_failed / support | :88 |
| E35 | E35-r2 | 12-10 13:41 | recorded | complete / not_estimable | :101 |
| E36 | E36-r2 | 12-10 13:32 | recorded | selfcheck_failed / support | :83 |
| E39 | E39-r3 (E39-r2 stopped by the lead, §95, because its closure included sealed entries; :105) | 12-12 04:56:08-04:56:12 | **ran, record pending** | rc 0 / support, result.json sha256 7a340354...; "lead reviews and records" (:154). No record line yet | :153-154 |
| E41 (quiet) | E41-r2 | 12-12 04:13-04:14 | recorded (§173: stands) | selfcheck_failed / contrary | :142 |
| E42 | E42-r2 | 12-10 11:37 | recorded | complete / support | :44 |
| E44 | E44-r2 | 12-10 11:44-12:03 | **not_run** | analysis_error, timeout. The analysis-only rerun E44-r2-analysis hit rc 124 (dv 49, §79), and class D is final | :48-50, :67 |
| E46 (quiet) | E46-r2 | 12-12 04:14-04:54 | recorded | complete / not_estimable | :145 |
| E47 | E47-r2 | 12-10 13:31-13:32 | recorded | complete / support | :81 |
| E48 | E48-r2 | 12-10 12:37-12:41 | recorded | selfcheck_failed / support | :59 |
| E49 (quiet) | E49-r2 | 12-12 04:54-04:55 | recorded (§173: stands) | selfcheck_failed / contrary | :148 |
| E50 | E50-r2 | 12-10 12:22-12:34 | recorded | complete / support | :54 |
| E51 | E51-r2 | 12-10 12:11-12:22 | recorded | rc 3, complete / not_estimable (no bundle) | :52 |
| E52 | E52-r2 | 12-10 09:52-11:29 | **not_run** | method_not_validated: fewer than 12 clusters (§38) | :37-41 |
| E56 | E56-r2 | 12-10 13:32 | recorded | complete / not_estimable | :91 |
| E57 | E57-r2 | 12-10 12:41 | recorded | complete / not_estimable | :62 |
| E58 | E58-r2 | 12-10 13:32 | recorded | complete / not_estimable | :86 |
| E59 | E59-r2 | 12-10 13:30-13:31 | recorded | complete / contrary | :79 |
| E60 | E60-r2 | 12-10 13:29-13:30 | recorded | selfcheck_failed / support | :77 |
| E64 | E64-r2 | 12-10 13:27-13:29 | recorded | selfcheck_failed / contrary | :73 |
| E65 | E65-r2 | 12-10 13:36-13:40 | recorded | selfcheck_failed / support | :97 |
| E43 | none | | **not_run, holdout_sealed** | §174(4); nothing read, listed or hashed | |
| E63 | none | | **not_run, holdout_sealed** | §174(4); nothing read, listed or hashed | |

**Totals across the 40 offline entries:**
- 35 have a run with an outcome. That is 34 recorded, plus E39-r3, whose record is pending.
- 5 are not_run with their own reasons: E15, E26, E32, E44 and E52.
- E43 and E63 are not_run, holdout_sealed.
- No offline entry is "not run: owner end".

## 5. Gaps

1. **T2 blocks 7-24.** The driver was invoked for "blocks 1..6" only. No log line, ROSTER line or deviation item records a decision on rows 25-96, so I listed them as "not run: owner end". Research should confirm, or name an earlier stop if one exists outside the files I read.
2. **M5a.** After the 10:13:33 dry-run refusal, ROSTER says "research to rule (end vs new W limit)". M6a/M6b then ran the plan16k config. I found no ruling text on M5a's remaining briefs, so I cannot say whether they are "not run (funds)" or superseded.
3. **CLI headless lanes and small experiments (MG-1205..1224, A1/A2/A3/A5).** I found no queue file or run folder in OUT, so it is not established whether any cell was queued for the RC1 window or only for the Jan 1 cap.
4. **E39-r3 record line.** It ran rc 0 with outcome support, but op.log has no RECORDED line after :154. The lead's record (and research's check of the §166(3) staging) is still owed.
5. **Registry and ledger.** main's results registry lists all 42 entries as not_run. The recorded outcomes above exist only in op.log and the run folders until the results write and ledger records land.
6. **Driver attribution.**
   - The R-1 driver name was not verified.
   - Which RP-031 stage-2 script copy ran (TMP rp031-s2.sh or rp031-s2b.sh) was not verified.
   - The X38 lane end times were not read per folder. Only the folder timestamps and dv 23-25 were used.
7. **Key mapping for X38 and RP-031.** These lanes are put on key 1 only because their sum matches the key-1 ledger to within 0.000454 (s163). No lane-log key label was found.
8. **Ledger figures.**
   - The final key-4 ledger value is derived, not logged.
   - Ring key-5 reservations are not logged.
   - No reservation release is logged for any key.
   - The ledger-vs-wire gaps in section 3 are unexplained.
9. **E15 reason wording.** op.log:133 records "runner timeout"; dv 65 corrects this to the zip64 bundle failure. The operator log itself is append-only and was not changed.
10. **Out of scope of OUT.** The MG-375 dry2 folder is in the MidiGenesis repo's out/x38-tools/dry2, not in OUT. I did not check it for MANIFEST.sha256 or index.csv.
11. **Holdout.** The E39-r2 sub-run folder list was read only up to E-29 in a truncated listing; I did not list it further, to stay clear of any sealed-entry names.

## 6. Disclosure: index.csv missing for three MIDI-lane folders (research §175, gap 8)

Added 2026-12-12 by the lead's close-out record (branch closeout/records), append-only; read-only checks, holdout pruned. Three MIDI-lane folders in OUT have no index.csv: `midi/M1c-3` (23 entries: start.json, end.json, before/after JSON, dry runs and the funk-1 s1-s3 song folders and logs; no songs/index.csv), `midi/M5a` (start.json, one before JSON and one dry run; nothing was sent after the dry-run refusal) and `midi-production/P2` (only P2-lead.log; P2's songs are under `midi/O-ext`, which has its index). The index is missing for these three folders and was not written afterwards: MidiGenesis-out is not changed by this record. The MIDI lane is exploratory and never evidence, so this does not affect any evidence entry or claim; any later use of these folders lists their files from the folder itself.


**More missing or partial song indexes (offline entries; research XC-10, added 2026-12-12).** These are listed here only. They are not written now; writing them is MG-3456, later. Their manifests declare songs, but no song index.csv is kept in C:/GIT/MidiGenesis-out/rc1/offline:
- E01-r2 (1350 songs)
- E07-r2 (50)
- E10-r2 (288)
- E29-r2 (3864)
- E59-r2 (240)
- E64-r2 (288)
- E65-r2 (1369)

Correction, 2026-12-12: MG-3456 wrote the 12 indexes it can (MidiGenesis-out e7b6e01a7, 33,325 rows). It cannot write indexes for E01, E07 and E29, because their rc1/offline folders hold no .mid files. The complete run folders of these three entries are in rc1/exec2-folders.

Addition, 2026-12-12 (lead): the original song indexes are no longer missing. For E01, E02, E04, E07, E10, E29, E59, E64 and E65, rc1/exec2-folders (MidiGenesis-out 437d346f4 and f90084f40) holds an index.csv whose sha256 equals songs.index_sha256 in the entry's manifest under rc1/offline. For E02 this is the full index of 600 songs; the partial copy of 345 rows named above is superseded.

E02-r2's stored copy is partial. `exec2-experiments/E-02/20261210T163744Z/songs/index.csv` (sha256 4951a7bb…) has 345 rows and was copied mid-run. The manifest's songs.index_sha256 is 604857697d9b… for 600 songs. The song sets were written under the run root's `out/experiments/E-NN/<run>/songs`.

## 7. End-of-lane custody of the frozen bin-root (research XC-10)

The compare ran 2026-12-12 13:35:38-13:35:48 EST, after the last offline line (04:56:12 EST). It was read-only: the lead's record, with nothing written in the bin-root.
- **Folder compared:** `C:/GIT/MidiGenesis/out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c/release`.
- **Manifest:** `docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`, commit cddd8b152, 46 files with sha256 and size.
- **Result:** 46 of 46 match on sha256 and size. 0 differ and 0 are missing. The folder holds 46 files, none unlisted, and none is newer than `record.json`.
- **Earlier compares:** the last ones were "re-hash 46/46" at RR-6B start (rc1-supp/room.log:723, 13:02:40 EST 12-11) and the 14 binaries at 00:36:51 EST 12-12 (op.log:115-129).
- **Operator log:** the result is also in a lead line appended at 13:37:35 EST to `rc1/offline/operator.log`.
- **Tool:** the only binary run in this close-out was a copy of the frozen `release/mg_evidence.exe` (sha256 07c1b190…), copied to C:/GIT/MidiGenesis-tmp/frozen-copy/. It was used for the results registry write.

## Dated notes

**2026-12-12, two corrections from a reader who did not write this record** (research rulings §241; deviations.md item 75). The text above is unchanged.
- **Section 3, totals.** 933.622328 USD billed and 938.731478 USD in the run logs are not final. The first count missed the log of the MG-642 rerun of 2026-12-08, which adds 0.590420 USD to both. The corrected totals are 934.212748 USD and 939.321898 USD. The rows per key and per share above do not contain this amount.
- **Section 3, last send on key 5.** The reader found 13:13:12 EST on 2026-12-11 for the last request that was sent; 13:13:31 is the time of its answer. The dispatch at 13:13:31.935 was refused before sending, as the record says above.
