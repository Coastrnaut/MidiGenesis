# B109: Receipt 1 refresh, process-only rows from rulings §79-§98 (2026-12-10, 15:21 EST)

Doc-only research agent. Written on `research/paper` at 5ab4c8bfd. This file refreshes
`agents-1210b/b96-receipt1-process-inventory.md` (snapshot 12:57-12:59 EST). It does not repeat b96: each row below
either adds a line b96 did not have or replaces the b96 row with the same id. Rows not named here stand as in b96.

**Sources read.** `rulings-2026-12-10.md` §79-§98 only (lines 1446-1864, by line range); `docs/lab/paper/deviations.md`
items 51 and 52 as they stand on main f5733c5c5 (they are not yet on research/paper). §27, §34 and §55 were not read.

**Outcome-blind.** No result.json, cells.jsonl, result field, status file, analysis output or MidiGenesis-out file was
opened. Cost and cell counts below are the process totals the rulings state (§92), quoted as given and not checked
here. No holdout path was opened, listed or searched. Nothing was built, run, spent or committed.

Columns: **Id**, **Status**, **Ruling** (§ = rulings-2026-12-10.md; DEV n = deviations.md item n), **Process facts**,
**Still owed** (who owes it).

## 1. Offline entries and their extra lines

| Id | Status | Ruling | Process facts | Still owed |
|---|---|---|---|---|
| E44-r2-analysis (DEV 49) | ended rc=124; class D final (replaces b96 §3 row "approved, not yet run") | §79, §87; backup §98 | Ran 13:05:20-13:20:20 EST, no build or test load, offline driver held. Hash-checked copy (491 files), fixtures 3b30d4a9b, mg_evidence 07c1b190, identical command. Hit the 900 s bound. envelope.json and stderr empty (e3b0c442...); E-44 has no new files; hashes in outputs.sha256. Backed up, 671 files (f162f975c). Never pooled; own row | Manuscript Slot D one sentence at T6 (research). No longer bound, no second rerun (would need the owner's words; not asked). Round 8 diagnostic profile of `mg_evidence entry analyze` on a copy (engineering; never feeds RC1) |
| E44 (frozen) | not_run of record, class D final (unchanged) | §69, §72, §79 | Load is ruled out as the cause of the timeout | none for RC1 |
| E39-r2 | stopped attempt; never reported as E39 or as any sub-entry | §94, §95, §96; DEV 52 | `mg_evidence run-all --only E39` (rc1-exec2, frozen bin-root) runs the registered depends_on closure as sub-runs by design (runall.cpp:109-118; registry.cpp:121-124, 137-140). Closure from plan.json: E02-E06, E08, E10, E17, E29, E31, E32, E43, E47, E50, E52, E57, E59, E63, then E39. Stopped ~15:1x EST during the E29 sub-run, before E31; stop logged in operator.log. No E43 or E63 sub-run started. E-06 and part of E-29 (quiet-window entries) sub-ran beside the paid lanes | Nothing more for the attempt. Sub-runs stand in for a non-quiet entry only if the primary-input-table sha256 equals the record's (hash comparison only, §95) |
| E39 (run of record) | queued: single-entry run over staged records, after the quiet window | §96, §97 | `mg_evidence run --entry E39` (no closure, no studio call; e39.cpp:4-9) in a fresh export of 3190b5597 (not the freeze worktree, bin-root or a slot). Only each closure entry's record files (result, manifest, raw json) copied byte for byte into `<root>/docs/lab/engineering/rounds/round6/results/E-NN/`; E39-r2 files never staged; E43/E63 shown not_run (holdout sealed). E29-derived primaries "pending E29 record" until it exists | Staging log with source path and sha256 on both sides (lead). Run after E06, E29, E41, E46, E49 records exist (lead) |
| E26 | not_run (replaces b96 "queued, normal driver, last") | §97, §98 | At 3190b5597 its steps run three live arms (`run-all --rerun-all`, a clean-room build and run, control copies) over every entry including E43 and E63. Reason: "frozen runner needs live sub-runs over a set that includes sealed entries" | Lead records the not_run when the offline queue closes. rc1-disclosure-register row; RC1 draft states it was not run and why, no reproducibility claim from it (research). Backlog: post-release reproduction run |
| E43 | not_run, holdout_sealed (unchanged) | §95, §96, §97 | Never started as a sub-run in E39-r2; shown not_run (holdout sealed) in E39 and E26 | none until release |
| E63 | not_run, holdout_sealed (unchanged) | §95, §96, §97 | As E43 | none until release |
| Offline queue (non-quiet) | 33 of 35 entries have run folders; E39 and E26 held | §96, §97 | Nothing skipped silently (lead fact) | Lead confirms every other non-quiet entry finished; any unreached entry stays queued (§96) |
| E06 | queued, quiet window | §80, §95 | Its E39-r2 sub-run is not its record | quiet-window run of record (lead) |
| E29 | queued, quiet window | §94, §95 | E39-r2/E-29 sub-run (partial) is not its record; never cited as E29 | quiet-window run of record (lead); then E39's E29 primaries |
| E41 | queued, quiet window | §80, §95 | none started | quiet-window run of record (lead) |
| E46 | queued, quiet window | §80, §95 | none started | quiet-window run of record (lead) |
| E49 | queued, quiet window | §80, §95 | none started | quiet-window run of record (lead) |
| E15 attempt 4 | queued, quiet window, last | §80 | unchanged from b96 | quiet-window run (lead) |

Quiet-window rule (§80, §86.4, §90): nothing else on the machine; gates and builds avoid it; every driver checks one
PAUSE marker at each boundary it controls (per song for P1, P2, O, P5; per line or segment for bench lines), and the
window opens only once every driver has logged "paused" and no bench process is alive. The marker is removed only
after the window's last entry ends.

## 2. Frozen ring (key 3)

| Id | Status | Ruling | Process facts | Still owed |
|---|---|---|---|---|
| RR-1a (attempt 2) | ended clean (replaces b96 "running") | §88 | Re-hash 46/46, rc 0; ring lock free at 14:05 EST | none for the run; class A (prov.) per b96 |
| RR-1b | ended clean (replaces b96 "not started") | §88 | Re-hash 46/46 (with RR-1a), rc 0 | as RR-1a |
| T1b L2 seg1 | ended (GO conditional, §88) | §88 | Dry run 14:05:55 EST (t1bseg 0266fca5, mw5.3 c14bdabc, P001-P010, @12, s4, medium) sent nothing; W = 214.841400; lead's C = 224.100468; research's check found a 0.004 gap (study spend 25.092000 vs 25.088). GO on C = S + 120.00 - exact study spend, using the lower C | lead logs the exact study spend beside C in T1b-run.log (§88) if not already done |
| T1b L2 seg2 | ended | §92 | No separate figure stated in §79-§98 | none |
| T1b L2 seg3 | ended rc 0 at 14:37:00 EST | §92 | Cost 3.795256 | none |
| T1b L2 (pooled) | complete | §74, §76, §92; DEV 50 | 3 segments; pooled cells.jsonl 30 rows, 30 distinct cells; 12.194636 USD in total; per-cell maximum 0.708464 (process totals as §92 states them). Segments pooled as one line; the split is a process fact | none for the run; class A (prov.) with T1b |
| RR-2..RR-5 | queued, protocol order | §83, §86 | Supplement cap 150; key 3 only (key 4 never) | GO per line (lead/research) |
| P3 (seeds 33-36) | approved, not started | §85 + addendum, §86, §89 | Cap 60, 4 rounds, last on key 3 after RR-2..RR-5. Key 4's spare no longer covers a P3-tail shortfall: any shortfall is "not run (funds)" | Own deviation item quoting the owner's words; frozen protocol sha read by research before GO (lead) |

Frozen-ring key rule (§87, §90; CLAUDE.md 7A): key 3 switches only to key 5, and only after O, P5 and P2 have ended;
until the key-4 fence landed no frozen line could reach a key switch. Key 3 never rolls onto key 4.

## 3. Key 4 (p1 stream)

| Id | Status | Ruling | Process facts | Still owed |
|---|---|---|---|---|
| Key-4 fence | live since 14:37:20 EST | §86, §90, §92; DEV 51 | One command on binary d53f26ae, rc 0. AFTER read from the live ledger: key-4 exhausted True in main; key-4 active, spent 0 in p1. Cap file 195.00 (ec5415a5). No live BEFORE line (helper printed a count); before state from the planted copy (~14:2x), correction logged; accepted as disclosed | none |
| P1 | running; exploratory, never evidence | §85, §86 + addendum, §89, §90 + addendum, §91, §92, §97; DEV 51 | Build "optimised build 65bcd68d7 + p1-stream patch 0a05f7f21" (reserve-build/v2p-streams-0a05f7f21, mg_qt_tests sha256 d53f26ae...421b; patch 2 files +59/-9, stream allow-list and test only). `--stream p1 --keys key-4`, arm-O flags (o-run.sh:72/:74). Protocol sha256 f2a31964...dc55 (main 2ad6add86). Cap 195.00, about 280 songs, cap or size ends it. Seed 1, one song at a time, briefs from the isolated writer in sealed hashed batches. Driver p1-run.sh 07ac2a61 (test 24/24) with the §92 funds fix: send while room >= 2.00, C = S + min(W, room); "not run (funds)" only below 2.00 or after a cap refusal. Never switches keys; a key-4 refusal ends P1. Row 6 (p1-0006): rc 3, provider.max_tokens at 8,192 output tokens, no repair pass, charged 0.184364; a failed cell, not resent; flags unchanged | Lead logs the funds-fixed driver sha (§92). Watch: lead reports if more than 3 of any 25 rows fail with provider.max_tokens; any flag change needs a protocol amendment and the owner's words (§97). Never pooled, no claims |

## 4. Key 5 (optimised stream) and the key-5 release

| Id | Status | Ruling | Process facts | Still owed |
|---|---|---|---|---|
| O / O-min | running at b96; no end fact in §79-§98 | §82, §83, §84, §86 | O's cap file 305 (300 + exactly 5.00 for P5, owner "Optimised build, key 5 (Rec.)", §82 addendum). Expected end ~15:45 EST (§84 question text) | ENDED mark and final reconciliation (lead) |
| P5 (cost pilot) | approved; GO pending | §80, §82 + addendum, §83 | v2 65bcd68d7, key 5, optimised stream; own driver, log, P5- prefix, sub-cap C = S + min(W, 5.00 - pilot spend). Dev briefs only; cost and process outcomes only; no metric, no arm comparison; pricing input for F0b-4 only (optimised-build costs, labelled so). Sends only between O rows (no concurrent writes to O's ledger); never in the quiet window. MG-1101 probe on an integ-next copy in reserve-build, 2 synthetic requests, <= 0.01 USD | Own deviation item with the owner's words; protocol sha read by research before GO (lead) |
| P2 | approved; not started | §85 + addendum, §86, §87 | Cap 60, about 50 pairs, key 5 after O and P5, never switches keys. Briefs from the isolated writer, pool disjoint from P1's, hashed and ordered before the first send. Pauses in the quiet window | Own deviation item; frozen protocol sha read by research before GO; 50 briefs (lead) |
| Key-5 release to the frozen ring | approved by the owner ("Yes, release key 5", 13:48 EST); not yet effective | §84, §86, §87 | Only after O, P5 and P2 have all ended; only for §83-queued lines within their caps, spend shown per key | Before the first frozen send on key 5 (lead reports, research confirms): (1) O ENDED and reconciled, P5 and P2 ended, no process on the optimised stream; (2) key-5 `--fence-main` lifted by one logged command with before/after lines; (3) both ledgers' key-5 totals side by side, no double count; (4) frozen no-send dry run shows key 5 selectable and the run lock free (never `fullsong --dry-run` or `--mock`) |

## 5. Deviation items 51 and 52

| Id | Status | Ruling | Process facts | Still owed |
|---|---|---|---|---|
| DEV 51 (P1 on key 4) | appended on main (f5733c5c5); not yet merged into research/paper | §85, §86, §89, §90, §91 | Quotes the owner's words (~13:51, 13:56, ~13:58, 14:10, ~14:15/14:20) and three lead-session answers; patch, binary sha, planted tests, protocol sha f2a31964...dc55 | Item text gives the pre-fix rule "C = S + min(W, cap - P1 spent)" and no driver sha; the §92 funds rule (send while room >= 2.00) and the new driver sha live only in the run log. Research to decide whether a later append is needed (append-only file) |
| DEV 52 (E39 closure sub-runs) | appended on main (f5733c5c5) with the owner's words ("Yes, append it (Recommended)", ~15:2x EST, lead session) | §94, §95 | States the closure lines, the contradiction with "no new CLI run", the stop before E31 and that no E43/E63 sub-run started | §95's scope also names the paid stop and record-equivalence by hash; the item names neither. It says "E39 is rerun later from those records" without §97's method (`run --entry E39` over staged records) or E26's not_run (§98). Possible later append (lead, owner's words) |

## 6. Row changes against b96 section 9

- Moved to ended: RR-1a (attempt 2), RR-1b, T1b L2 seg1-3, E44-r2-analysis (rc=124, D final).
- Moved to not_run: E26 (§98). E43 and E63 unchanged (sealed).
- New rows: E39-r2 (stopped attempt), key-4 fence, P1 (running), P2, P3, P5 (approved, not started), key-5 release.
- Still queued: E39 (single-entry over staged records), quiet window E06, E29, E41, E46, E49 and E15 attempt 4;
  RR-2..RR-5.
- Not covered by §79-§98: M6a/M6b ends, b96 U items 1-7. Those stay as b96 lists them.
