# Exploratory lane closeout reports (RP-207): shells

**Update 2026-12-13.** The paired estimates of T1b, RR-1 and P3 (rulings §245, §246) and of protocol O and P2 (§247, §248) are now computed.
They are in Slot K of `docs/lab/paper/manuscript.md`. Statements below that an estimate is not computed describe the state before.

Written 2026-12-10 ~20:15 EST by a research agent, outcome blind: no run folder, MidiGenesis-out content, cells file,
lane-log result field, ledger CSV or rulings-2026-12-10.md was read; no holdout path was searched or opened. No money,
provider call, build or token. Spec: `specs/rp-207-exploratory-lane-closeout-reports/`.

Template: `docs/lab/research-review-audit/agents-1210b/b134-closeout-templates.md` (commit f9c846471, git-blob sha256
`d2da9809781d0bf5079124764ad14fd16b2231aa942581450cc0c7c88d5bad16`). Each section below copies its b134 section
unchanged (field table, line rules, allowed and forbidden sentences); "§" inside the copied text means a section of
rulings-2026-12-10.md, as in b134, and is cited, not read here.

**Every report in this file is exploratory, not evidence.** Never an RC1 entry, never counted in any study's n, never
pooled across lanes, segments or studies (one labelled O + P2 sensitivity row is the only exception, b134 §2/§5). P1 is
not a closeout here; its fields may be cited only through `p1-scale-reference-fields.md` (steer.md 844e3741f §3).

Fill rule: a section is filled only after the lead's ENDED reference for that lane, only from the lead's process facts,
each value citing its fact (message time EST or lead log path:line); a field the lead cannot give is "unknown (lead:
reason)". Each filled section ends with the wording check line (spec FR-010).

Placeholder count: in each section (from one `##` heading to the next), count the opening curly brackets, for example
with the search box of a text editor. Each one starts a place still to fill in, so a filled section has 0. While the
shells were open, each section had the same count as its section in b134. Text before the first `##` heading has none.

## Protocols (shas at 2026-12-10, research/paper)

| Lane | Protocol | Last commit | git-blob sha256 (prefix) |
|---|---|---|---|
| T1b | `docs/lab/research-review-audit/t1b-protocol.md` | cc00354b1 | d63e947c6dd370d4 |
| RR-1..RR-5 | `docs/lab/research-review-audit/rr-replication-protocol.md` | c255a3fc2 | 262284573a3d2e33 |
| P3 (RR-6+) | `docs/lab/research-review-audit/surplus-options/p3-rr-more-seeds.md` | 56fad1a88 | 199aee86a9228a59 |
| P2 | `docs/lab/research-review-audit/surplus-options/p2-o-extension.md` | 6a58f18c1 | 4865875e49c92614 |
| O | `docs/lab/engineering/runs/o-protocol.md` (on main; handoff H3) | 2ae08d24d | febea772db7773e2 |
| P5 | `docs/lab/engineering/runs/p5-protocol.md` (on main; handoff H3); research check `lanes/p5-check.md` | beedadd2d | 6b5b274e0d5ef5f8 |

## Common rules (b134 §0, copied)

| Rule | Source |
|---|---|
| Label every lane "exploratory, not evidence"; never an RC1 entry, never counted in any study's n | §80.1, rr §5, t1b title, p1 |
| Spend: billed USD from wire logs is the figure; booked USD is shown beside it, labelled; the cells.jsonl `usd` fallback only as a labelled "not G5" sensitivity | §45 |
| Share-vs-ring gaps are stated "unreconciled, under review", never as zero; zero-token refusals are operational and their bookings corrected in the reconciliation | §62, CLAUDE.md key rules |
| A refusal before any token is rerun as the same cell (attempt 2, own folder); a refusal after answered calls is never resent | §43.7, §87 |
| A 429 is operational and never a resend or a key switch | §92, CLAUDE.md per-lane keys |
| Per line, report the count of truncated role answers as a process field, and add: "includes offline fallback parts where roles were truncated" | §70.3 |
| Per-cell tail alarm (> 6.00 USD) and every PAUSE-marker pause are reported with times; a pause is not a stop | §76(b), §90, §100 |
| Units not reached are "not run (funds)" or "not run (budget)", with the reason; nothing is skipped silently | §74, §87, §89 |
| All times in EST (`TZ=EST5EDT`) | owner rule |
| Never pool across lanes, never compare lanes, except the comparisons named as allowed in a lane's section | §99, §104, p2, p3 |
| No musical metric is read or reported in a closeout; closeouts are process facts only | §80.5, §61 (L47), t1b §8 |

Common forbidden wording (all lanes): "better", "improved", "caused", "reduced failures by", "the model can/cannot",
any quality judgement, any rate pooled over segments or lanes, any figure not traceable to a named log line and sha.


## 1. Frozen ring: RR-1..RR-5, T1b L1-L6, P3 (status: filled 2026-12-11; non-writer checks owed)

Label: exploratory, not evidence. Template count 48 per instance (one §1a table plus its sentences per line or
segment). Instances to fill, in the §86 line order b134 gives: RR-1 (RR-1a/RR-1b as one line), T1b L1, L3, L4, L5,
L6 (L2 has its own section below), RR-2, RR-3, RR-4, RR-5, P3 (RR-6+). Facts received: see the Facts received log and the handoff trace (lead facts commit
1a3856667; ring ENDED reference `midi/addon-block.log:26`, 2026-12-11 13:13:32 EST, lead §0.1 item 10).


Lines in fixed order (§86 map): RR-1a, RR-1b, T1b L1-L6 (segmented), RR-2..RR-5, P3 (seeds 33 onward).
Binary: frozen 3190b5597 bin-root, re-hashed 46/46 before each line (t1b §2). Standing GO per line (§100).

### 1a. Per-line process-fact tables (filled 2026-12-11)

Sources for every value below (shared rule §1.3 form 1 unless marked): `room.log` = MidiGenesis-out
`rc1-supp/room.log`; `T1b-run.log`, `T1b-ext-run.log`, `addon-block.log` = MidiGenesis-out `midi/...`; all at
MidiGenesis-out commit 25b6248625f9d0e9ff1cd965a92186b25fce9f55, each file's sha256 in the first-seen lines of
`specs/rp-207-exploratory-lane-closeout-reports/handoff.md`. "lead table" = the lead's per-key table copied word for word
into that handoff (form 2, commit 1a3856667). "dl:" = `docs/lab/paper/v2/deviation-log.md` at origin/main c32f99dc9.
"wire" = computed by the filler from each line's own `wire.jsonl` (and `checkpoint.jsonl` for the bench join), fields
of the step 2 field line only. Billed = `charged_usd` over result rows with `usage_reported` true; booked, not billed =
the rest, as rules file §8. Mean per cell = line billed (all attempts) / cells that reached the model (§1.6). Binary
sha256 on every frozen-ring line: 379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741 (shortened 379ee276 below), from the lead facts of
2026-12-11 ~15:20 EST (§3; `rc1-supp/operator-binary.log:1`, :268 and `midi/operator-binary.log:2`, :503; every
binary_sha256 entry in rc1-supp/operator-binary.log and every one in midi/operator-binary.log outside T2 and the
preflight is this value), with the logged bin-root re-hash beside it. Truncated role answers: wire result rows with
`stop_reason` `max_tokens` (the lead's named field; producer at frozen 3190b5597 `tests/tools/real_validation.cpp:501`,
`failure_code`/`failure_kind` at :519-521 only when not ok, the results array at :555-561); the number of those rows
that also carry `failure_code` `response.truncated` is given beside it. The lane logs' own count (rlib.sh:66-68) also
adds every not-ok row.

RR-1 (RR-1a, RR-1b) and RR-2, exploratory, not evidence

| Field | RR-1 (RR-1a, RR-1b) | RR-2 |
|---|---|---|
| Line / segment id; protocol sha; driver sha; wrapper sha | RR-1 = segments RR-1a (seed 31) and RR-1b (seed 32); `rr-replication-protocol.md` c255a3fc2 (262284573a3d2e33); driver rr.sh 508048a9 through rr-after-t1b.sh 50052f16ff33588b (RR-run.log:2, :4, prefixes as logged; rr.sh 508048a9 is today's file, its sha at RR-1a time is unsourced because older .bak copies exist, lead facts §3); wrapper rvr.sh 6e8930ac842fd894 (today's file, lead facts §3) | RR-2; protocol as RR-1; chain rr2-5-chain.sh d58327a9ee235198, driver rr.sh (run-time sha unsourced, as RR-1), wrapper rvr.sh 6e8930ac (lead facts §3) |
| Binary sha256 and re-hash result | 379ee276; re-hash 46/46 at each start and END CLEAN (room.log:407, :412, :413, :418) | 379ee276; 46/46 (room.log:419, :424) |
| Key used; key-switch events | key 3 (room.log:410, :416); none | key 3 (room.log:422); none |
| Start / end EST; pauses | RR-1a attempt 2 12:44 to 13:23 (room.log:407, :409); RR-1b 13:23 to 14:02 (:413, :415); no pause logged | 19:43 to 19:57 (room.log:419, :421); no pause logged |
| Dry-run W; S at line start; C logged; formula | RR-1a W 202.612990, S 219.371478, C 369.371478; RR-1b W 202.612990, S 232.635402, C 369.371478 (room.log:408, :410, :414, :416); §52 RR, C = S + min(W, 150 - supplement spend) | W 67.385080, S 246.577974, C 313.963054 (room.log:420, :422); §52 RR |
| Cells planned / sent / reached the model | 120 / 120 / 120 (RR-1a 60/60/60, RR-1b 60/60/60); planned = cells in the checkpoint, no not-run unit logged | 60 / 60 / 60 |
| rc classes | RR-1a attempt 2 rc 0 (room.log:409); RR-1b rc 0 (:415); RR-1a attempt 1 rc 97, nothing sent (:405-406) | rc 0 (room.log:421) |
| Provider-refused cells | 0 | 0 |
| Spend billed / booked; mean per cell; max per cell | line total (sum of segments) billed 27.21, booked 0.00 (RR-1a 13.263924, RR-1b 13.942572; lead table equal); mean 0.2267; max 0.6095 (claude-tools\|P017\|31); per segment mean 0.2211 / 0.2324, max 0.6095 / 0.5509 | billed 5.52, booked 0.00 (5.523324, lead table equal); mean 0.0921; max 0.1835 |
| Tail alarms (> 6.00); truncated role answers | 0; 0 | 0; 0 |
| Not-run units and reason | none | none |
| Attempts; attempt-2 reruns; key of each attempt (note 001 L-5) | RR-1a attempt 1 (12:40, folder RR-1a-attempt1-1240, no wire log, dispatched nothing, rc 97; RR-run.log:3) and attempt 2 (folder RR-1a, key 3); RR-1b attempt 1 only (key 3). Class of RR-1a attempt 1: same run (item R-A, closed by the owner's ruling below) | 1 attempt, key 3 |

Timeouts and cancels: RR-1 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 399 dispatched requests (all
attempts, cancelled attempts included). RR-2 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 120.

Balance: RR-1 planned 120 = 120 finished + 0 not run (funds) + 0 not run (cap) + 0 not run (time) + 0 stopped mid-cell
+ 0 provider-side (item R-A closed: attempt 1 counts as the same run).
Balance: RR-2 planned 60 = 60 finished + 0 + 0 + 0 + 0 + 0.

Item R-A (closed 2026-12-11): RR-1a attempt 1 sent nothing and the cells were rerun on the same key; the lead's fix
note (RR-run.log:3, 12:41:40) reached MidiGenesis-out in commit f7d57f79a at 12:46:10 EST, after the rerun start.
Owner ruling, relayed verbatim by the PM (asked about 15:50 EST 2026-12-11; `specs/rp-207-exploratory-lane-closeout-reports/handoff.md:958`, decision log): "yes, count it as the same run". A
same-key restart after a first attempt that sent nothing counts as the same run under note 002 §1.7, so the 60 RR-1a
cells keep their class (finished), not class 4.

RR-3, RR-4, RR-5, exploratory, not evidence

| Field | RR-3 | RR-4 | RR-5 |
|---|---|---|---|
| Line / segment id; protocol sha; driver sha; wrapper sha | RR-3 (aisong, 30 one-brief folders RR-3-P001..P030); protocol as RR-1; chain, driver and wrapper as RR-2 | RR-4 (bench); same | RR-5 (aisong, RR-5-P001..P030); same |
| Binary sha256 and re-hash result | 379ee276; 46/46 (room.log:425, :519) | 379ee276; 46/46 (room.log:520, :529) | 379ee276; 46/46 (room.log:530, :625) |
| Key used; key-switch events | key 3 (room.log SUMMARY lines, e.g. :428); none | key 3 (room.log:526); none | key 3 (lead table); none |
| Start / end EST; pauses | 19:58 to 20:45 (room.log:425, :519); none logged | 20:45 to 22:32 (room.log:520, :525); none logged | 22:32 to 23:20 (room.log:530, :625); none logged |
| Dry-run W; S at line start; C logged; formula | W 46.700690 to 46.700900 per brief; C per brief 298.802188 to 315.316412 (room.log:427 to :516); S at start 252.101298 (room.log:428); §52 RR | W 56.092850, C 325.250340 (room.log:521); S 269.157490 (:526); §52 RR | W 46.700690 to 46.700900 per brief; C per brief 336.566160 to 352.613608 (room.log:532 to :614); S at start 289.865270 (room.log:533); §52 RR |
| Cells planned / sent / reached the model | 30 / 30 / 30 | 300 / 300 / 300 | 30 / 30 / 30 |
| rc classes | 28 of 30 rc 0; 2 of 30 rc 3 (P001, P011; rc lines room.log:428, :459, each followed by "failed brief, counted"); failure_code class: none (no failed request in either brief; plan.status refused, plan.reasons mgl.parse.unexpected_token (P001) and mgl.arr.unknown_instrument (P011), result.json) | line rc 0 (room.log:525) | 27 of 30 rc 0; 3 of 30 rc 3 (P013, P025, P027; rc lines room.log:569, :606, :613); failure_code class: none (no failed request; plan.status refused, plan.reasons mgl.arr.unknown_instrument (P013), lint.range.role_gate (P025), mgl.parse.unexpected_token (P027), result.json) |
| Provider-refused cells | 0 | 0 | 0 |
| Spend billed / booked; mean per cell; max per cell | billed 17.06, booked 0.00 (17.056192; lead table equal); mean 0.5685; max 0.7317 (P025) | billed 20.71, booked 0.00 (20.707780; equal); mean 0.0690; max 0.1815 | billed 16.69, booked 0.00 (16.687636; equal); mean 0.5563; max 0.7382 (P017) |
| Tail alarms (> 6.00); truncated role answers | 0; 89 (2 of them failure_code response.truncated) | 0; 1 (1 response.truncated) | 0; 84 (4 response.truncated) |
| Not-run units and reason | none | none | none |
| Attempts; attempt-2 reruns; key of each attempt | 1 attempt per cell, key 3 | 1 attempt, key 3 | 1 attempt per cell, key 3 |

Timeouts and cancels: RR-3 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 679 dispatched requests (all
attempts, cancelled attempts included). RR-4 0, 0, 0 out of 300. RR-5 0, 0, 0 out of 654.

Balance: RR-3 planned 30 = 30 finished + 0 + 0 + 0 + 0 + 0. RR-4 planned 300 = 300 finished + 0 + 0 + 0 + 0 + 0. RR-5
planned 30 = 30 finished + 0 + 0 + 0 + 0 + 0 (rc 3 cells with a model outcome are class 1, §1.2).

T1b L1, L3, L4, L5, L6, exploratory, not evidence (L2 in section 6)

| Field | L1 | L3 | L4 | L5 | L6 seg1-2 | L6 seg3 |
|---|---|---|---|---|---|---|
| Line / segment id; protocol sha; driver sha; wrapper sha | L1, one segment; `t1b-protocol.md` cc00354b1 (d63e947c6dd370d4); wrapper mw5 fa944a6c8f01447047db954daed743351083b6c2f6e8706c728be8c7d9f7ce09 (T1b-run.log:5); driver unknown (lead: no checkable citation) | seg1-seg3 (P001-P010, P011-P020, P021-P030; T1b-run.log:54); wrapper mw5.3 c14bdabc3aa73ac1c2acdb65354c246b747987764b7042a88213ae75e4029ada; driver t1bseg.sh 0266fca5 via chain t1b-l3-l6.sh 8b17ad4f0a8b336fd232648df3ac853335a134ae0cd2219f6dea2f744b5c63f6 (T1b-run.log:53, :58) | as L3 (T1b-run.log:83, :87) | as L3 (T1b-run.log:112, :116) | L6 seg1-seg2 (P001-P020; T1b-run.log:141); as L3 (:145, :157) | L6 seg3 (P021-P030; :141), its own line under rules file §6: driver t1bseg580.sh 2006ccd735340ff06841bea21569d58b47c1cbc07d4c07b418e67748dfd3bcbc via t1b-chain580.sh 5b3b9bfe42c64ca5d200b215e7f3b21b90944d4539a0a68026e2ff3f105fd278 (T1b-run.log:165); wrapper mw5.3 c14bdabc (:171) |
| Binary sha256 and re-hash result | 379ee276; re-hash result not logged in the T1b lines read | same | same | same | same | same |
| Key used; key-switch events | key 2 (lead table, key-2 row); none | key 3 (lead table); none | key 3; none | key 3; none | key 3; none | key 3; none |
| Start / end EST; pauses | 09:47 to 10:13 (T1b-run.log:5, :6) | 17:42 to 18:08 (:58, :77) | 18:08 to 18:32 (:87, :106) | 18:32 to 19:05 (:116, :135) | 19:06 to 19:30 (:145, :159); PAUSE marker T1b-PAUSED set 19:18 during seg2, chain stopped at the seg2/seg3 boundary 19:30 (:158, :164) | 19:30 to 19:41 (:171, :172); started by the handover chain (:164-171); operational pause: PAUSE marker (chain handover) 19:30 to 19:30 EST |
| Dry-run W; S at line start; C logged; formula | W 189.551220, S 104.100844, C 224.100844 (T1b-run.log:1, :4); §74+§88 T1b, C = S + min(W, 120.00 - study spend) | W 214.841400 / 214.841520 / 214.840320; S 141.387104; C 224.100844 each segment (:57, :66, :75) | W 63.183900 / 63.183960 / 63.183360; S 152.579476; C 215.763376 / 218.909660 / 222.759092 (:86, :95, :104) | W 63.183900 / 63.183960 / 63.183360; S 162.874868; C 224.100844 each (:115, :124, :133) | W 214.841400 / 214.841520; S 176.544640; C 224.100844 each (:142, :144, :154, :156) | W 214.840320; S 187.530828; C 224.100844 with key room 84.382244 (:167, :170); booking cap 400.00 to 580.00 (:166) |
| Cells planned / sent / reached the model | 30 / 30 / 30 | 30 / 30 / 30 | 30 / 30 / 30 | 30 / 30 / 30 | 20 / 20 / 20 | 10 / 10 / 10 |
| rc classes | rc 0 (:6) | rc 0 each segment (:59, :68, :77) | rc 0 each (:88, :97, :106) | rc 0 each (:117, :126, :135) | rc 0 each (:148, :159) | rc 0 (:172) |
| Provider-refused cells | 0 | 0 | 0 | 0 | 0 | 0 |
| Spend billed / booked; mean per cell; max per cell | billed 11.49, booked 0.00 (11.492732; lead table equal); mean 0.3831; max 0.5968 | 11.19, 0.00 (11.192372; equal); mean 0.3731; max 0.7470 | 10.30, 0.00 (10.295392; equal); mean 0.3432; max 0.6103 | 13.67, 0.00 (13.669772; equal); mean 0.4557; max 0.6926 | 10.99, 0.00 (10.986188; seg1 5.191132 + seg2 5.795056, T1b-run.log:149, :160); mean 0.5493; max 1.0004 | 4.73, 0.00 (4.729220, T1b-run.log:173); mean 0.4729; max 0.7656. L6 total 15.715408 (lead table equal) |
| Tail alarms (> 6.00); truncated role answers | 0; 0 | 0; 0 | 0; 0 | 0; 2 (1 response.truncated) | 0 (the lead's log-only alarm at its own lower threshold lists claude-tools\|P004\|s4 at 1.000372, T1b-run.log:151-152); 1 (1 response.truncated) | 0; 0 |
| Not-run units and reason | none | none | none | none | none | none |
| Attempts; attempt-2 reruns; key of each attempt | 1 attempt, key 2 | 1 attempt per segment, key 3 | same | same | same | 1 attempt, key 3 |

Settings per line (rules file §6): model claude-opus-5-5 (wire dispatch `model`, every line); effort medium for L1, L3
and L4 and high for L5 and L6 (the `--effort` argument in each segment's start line); binary 379ee276 on every line. Within L1, L3, L4 and L5
the segments share binary, model, effort, driver and key, so each is one line. L6 seg3 ran under a changed driver
(t1bseg.sh 0266fca5 / t1b-l3-l6.sh 8b17ad4f to t1bseg580.sh 2006ccd7 / t1b-chain580.sh 5b3b9bfe, T1b-run.log:165),
so under rules file §6 L6 is reported as two lines, L6 seg1-2 and L6 seg3 (non-writer finding N-11).

Timeouts and cancels: L1 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 154 dispatched requests (all
attempts, cancelled attempts included); L3 0, 0, 0 out of 156; L4 0, 0, 0 out of 145; L5 0, 0, 0 out of 157; L6 seg1-2 0, 0, 0
out of 117; L6 seg3 0, 0, 0 out of 52.

Balance: L1, L3, L4 and L5 each: planned 30 = 30 finished + 0 + 0 + 0 + 0 + 0. L6 seg1-2: planned 20 = 20 finished + 0 +
0 + 0 + 0 + 0. L6 seg3: planned 10 = 10 finished + 0 + 0 + 0 + 0 + 0.

P3 (RR-6+, seeds 33-36), exploratory, not evidence

P3 is reported per segment only: the key changed (3 to 5) and the driver changed (rrx4, rrx5, rrx6), rules file §6.
Each cell sits in the segment of its record attempt, with its billed and booked USD over all attempts (note 002 §1.5).

| Field | P3-33 attempt-1 segment | P3-33-e2 (end step) | P3-34 seg1 | P3-34 seg2 | P3-34-r2 (rerun) | P3-35 | P3-36 |
|---|---|---|---|---|---|---|---|
| Line / segment id; protocol sha; driver sha; wrapper sha | `surplus-options/p3-rr-more-seeds.md` 56fad1a88 (199aee86a9228a59); rrx4 af882f6c596cf27676c44940c7ceffb0bd1cb806c8a3613fcc241c2fef34b481 via p3b-chain dbd3e178 (room.log:642, :643); wrapper unknown (lead: no checkable citation) | rrx5 d27402884bac4705d046612db79b2827eb819539004fd42744e484cc63c21675, rvx5 898c2a0a2b221c7f01e207250fc0cfdbca03859b564cd16a6a3483ed99712e10 (room.log:697) | rrx4 af882f6c (room.log:651) | rrx4 af882f6c, same process resumed (dl:239) | rrx6 b154726588bf82e55a1e4c6e965aca94eebad5ac484171f7281eefacb003dc71, rvx6 360bd6e0... (room.log:710) | rrx4 af882f6c (room.log:677) | rrx4 af882f6c (room.log:686) |
| Binary sha256 and re-hash result | 379ee276; 46/46 (room.log:643) | 379ee276; 46/46 (:697, :707) | 379ee276; 46/46 (:651) | 379ee276; 46/46 (:670) | 379ee276; 46/46 (:720) | 379ee276; 46/46 (:677, :685) | 379ee276; 46/46 (:686, :693) |
| Key used; key-switch events | key 3 (lead table) | key 5 (room.log:703) | key 3 (room.log:661) | key 5 (room.log:668); switch key 3 to key 5 at 09:29 EST, reason spend refusal (lead table §0.1 item 6; wire key_ring event) | key 5 (room.log:716) | key 5 (room.log:683) | key 5 (room.log:691) |
| Start / end EST; pauses | 23:59 (12-10) to the host reboot 00:30 (12-11) (room.log:643; dl:235); operational pause: host reboot 2026-12-11 00:30 to 09:09 EST (room.log:655; dl:235) | 12:07 to 12:17 (room.log:697, :702) | 09:08 to 09:29 (room.log:651, :660) | 09:29 to 09:48 (room.log:667) | 12:18 to 12:19 (room.log:710, :715) | 09:58 to 10:39 (room.log:677, :682); operational pause: planned host reboot (cancelled) 09:48 to 09:58 EST (room.log:674) | 10:39 to 11:18 (room.log:686, :690) |
| Dry-run W; S at line start; C logged; formula | W 202.612990, S 306.552906, C 366.552906 (room.log:645-646); p3 formula §148(b), C = S + min(W, research room, key room, group room) | W 202.612990, S 360.807339, C 366.552906 (room.log:699-700) | W 202.612990, S 317.659467, C 366.552906 (room.log:653-654) | W 202.612990, S 325.356211, C 366.552906 (room.log:664-665) | W 202.612990, S 364.144419, C 366.552906 (room.log:712-713) | W 202.612990, S 332.155367, C 366.552906 (room.log:679-680) | W 202.612990, S 346.980935, C 366.552906 (room.log:688-689) |
| Cells planned / sent / reached the model | 46 sent (45 finished plus in-flight claude-tools\|P023\|33); record-attempt cells 45 / 45 / 45 | 15 / 15 / 15 (claude-tools\|P023\|33 attempt 2 plus the 14 never-sent P024-P030 cells, dl:236) | 33 sent; record-attempt cells 32 / 32 / 32 | 27 / 27 / 27 | 1 / 1 / 1 (claude-direct-mgl\|P017\|34, attempt 2) | 60 / 60 / 60 | 60 / 60 / 60 |
| rc classes | no rc: the line ended interrupted by the host reboot (dl:235; RRX/P3-33.interrupted) | rc 0 (room.log:702) | rc 3 at the spend refusal (room.log:660) | rc 0 (room.log:667) | rc 0 (room.log:715) | rc 0 (room.log:682) | rc 0 (room.log:690) |
| Provider-refused cells | 0 | 0 | 0 (the one refusal was a spend refusal, item below) | 0 | 0 | 0 | 0 |
| Spend billed / booked; mean per cell; max per cell | billed 10.613120 for its 45 record cells (attempt-1 folder total 10.860316 and booked 0.246245, lead table equal; the in-flight cell's 0.247196 billed and 0.246245 booked go with its record attempt in P3-33-e2); mean 0.2358; max 0.5581 | billed 3.584276, booked 0.246245 (cell P023\|33 over both attempts); mean 0.2390; max 0.6874 (claude-tools\|P023\|33, both attempts) | billed 7.412400 for its 32 record cells (folder total 7.503664 and booked 0.193080, lead table equal); mean 0.2316; max 0.5978 | billed 6.799156, booked 0; mean 0.2518; max 0.5766 | billed 0.241624 (0.091264 attempt 1 + 0.150360 attempt 2), booked 0.193080 (attempt 1's refused request); mean 0.2416; max 0.2416 | billed 14.825568, booked 0; mean 0.2471; max 0.6111 | billed 13.826404, booked 0; mean 0.2304; max 0.5880 |
| Tail alarms (> 6.00); truncated role answers | 0; 0 | 0; 0 | 0; 0 | 0; 0 | 0; 0 | 0; 0 | 0; 0 |
| Not-run units and reason | the 14 never-sent cells ran later as attempt 1 in P3-33-e2 (rules file §4) | none | none | none | none | none | none |
| Attempts; attempt-2 reruns; key of each attempt | claude-tools\|P023\|33 attempt 1, key 3: cancelled (host reboot), done check: no own output (dl:235), not scored; listed beside its record attempt | claude-tools\|P023\|33 attempt 2 (reboot rerun, the record attempt), key 5; other 14 cells attempt 1 | claude-direct-mgl\|P017\|34 attempt 1, key 3: request #2 spend refusal 09:29, 0 tokens (dl:240); class 2 | none | claude-direct-mgl\|P017\|34 attempt 2 (spend-refusal rerun, the record attempt), key 5 | 1 attempt per cell | 1 attempt per cell |

P3 line total (sum of segments): billed 57.30, booked 0.44 (57.302548 and 0.439325). Not-run units: P3:37 and P3:38 not
run, lead words "not run (funds: research share)" (addon-block.log:4, :6; dl:250); a refusal by a share check before
dispatch is class 4 (§1.2); their cell count is not in the lead facts.

Timeouts and cancels: P3 0 timeouts, 0 stream idle, 1 cancelled (host reboot), out of 823 dispatched requests (all
attempts, cancelled attempts included). The 1 is the unanswered dispatch of claude-tools\|P023\|33 attempt 1.

Balance: P3 planned 240 cells of P3:33-P3:36 = 240 finished + 0 not run (funds) + 0 not run (cap) + 0 not run (time) + 0
stopped mid-cell + 0 provider-side (per segment: 45, 15, 32, 27, 1, 60, 60 finished). Units P3:37 and P3:38: not run
(funds: research share), cells not counted (lead gives no cell count).

RND RR-6B and T1b-ext (pairs 41, 42), exploratory, not evidence

These two lines ran on the frozen ring after P3 and are not in the shell's instance list; they are filled here in the
same table so that no ring spend is left unreported. RR-6B is the RND balanced round (dl:252); T1b-ext is pairs 41 and
42 of the T1b add-on (dl:251).

| Field | RND RR-6B | T1b-ext P41@6 | T1b-ext P41@12 | T1b-ext P42@6 |
|---|---|---|---|---|
| Line / segment id; protocol sha; driver sha; wrapper sha | RR-6B; protocol unknown (lead: no checkable citation); driver rrx2.sh cc7804d558a7aee1, wrapper rvx.sh aa98f0e9f5f8ba2c, run by addon-block5.sh f51a2bcd306c2c9c (lead facts §1, §3; rrx2.sh:95 plans claude-tools, prompts 30, seeds 57,58) | P41at6 seg1-seg3; wrapper mw5.4 9dfb3752a870152d278c3a661459235e59f9ef5daf61410a9ef026427f2930a7 (T1b-ext-run.log:8); driver t1bext-seg2.sh cb30373ef338c302, run by addon-block4.sh 8b89d5133287a0ad (dl:250; lead facts §3) | as P41@6 (T1b-ext-run.log:36) | as P41@6 (T1b-ext-run.log:69) |
| Binary sha256 and re-hash result | 379ee276; 46/46 (room.log:723) | 379ee276; re-hash not logged in the lines read | same | same |
| Key used; key-switch events | key 5 (room.log:726); none | key 5 (lead table); none | key 5; none | key 5; none |
| Start / end EST; pauses | 13:02 to 13:13 (room.log:723, :725) | 11:19 to 11:42 (T1b-ext-run.log:8, :27) | 11:42 to 12:06 (:36, :55) | 12:44 to 13:02 (:69, :88) |
| Dry-run W; S at line start; C logged; formula | W 67.385080, C 368.460555 with key room 4.165776 (room.log:724); S 364.294779 (:726) | W 63.183900 / 63.183960 / 63.183360; S 192.260048; C 222.260048 each (:7, :16, :25); C = S + min(W, 30.00 - pair spend, key room) | W 214.841400 / 214.841520 / 214.840320; S 202.643608; C 222.260048 each (:35, :44, :53) | W 63.183900 / 63.183960 / 63.183360; S 212.845308; C 220.305168 each (:68, :77, :86) |
| Cells planned / sent / reached the model | 60 / 42 / 42 (planned: rrx2.sh:95; the checkpoint's 85th dispatch row, claude-tools\|P022\|57#1 at checkpoint.jsonl:169, was refused by the cost cap before sending, :170: not sent, not booked; wire 84 = checkpoint 84 after it) | 30 / 30 / 30 | 30 / 30 / 30 | 30 / 22 / 22 (planned: T1b-ext-run.log:64; checkpoint rows claude-tools\|P022\|42#4 :207-208 and claude-tools\|P023\|42#1 :209-210 refused by the cost cap before sending: not sent, not booked; wire 103 = checkpoint 103 after them) |
| rc classes | binary rc 3 (room.log:725); stopped by its cap, nothing resent (:727); the driver then exits 9 by rlib.sh stop() (rlib.sh:12) and the block logs "rc=9 or not clean" and exits 6 (addon-block5.sh:110; addon-block.log:26) | rc 0 each segment (:9, :18, :27) | rc 0 each (:37, :46, :55) | seg1 rc 0, seg2 rc 0, seg3 binary rc 3 (T1b-ext-run.log:70, :79, :88); driver and block rc 5 (t1bext-seg2.sh:33 stop(); addon-block4.sh:104; addon-block.log:18; dl:251); censored (dl:251) |
| Provider-refused cells | 0 result rows with a provider failure code | 0 | 0 | 0 |
| Spend billed / booked; mean per cell; max per cell | billed 4.04, booked 0.00 (4.035544; lead table equal); mean 0.0961; max 0.2091 (claude-tools\|P010\|57) | billed 10.383560, booked 0; mean 0.3461; max 0.5768 | billed 10.201700, booked 0; mean 0.3401; max 0.7580 | billed 7.294084, booked 0; mean 0.3315; max 0.5652 (claude-tools\|P017\|42). Line total T1b-ext 27.879344 (lead table equal) |
| Tail alarms (> 6.00); truncated role answers | 0; 0 | 0; 0 | 0; 0 | 0; 1 (0 response.truncated) |
| Not-run units and reason | 18 cells of RR-6B not run (cap): claude-tools\|P022\|57 refused before sending and 17 cells never dispatched (room.log:727); RR-7C, RR-8D, RR-9C not run, lead words "not run (funds: key-5 room below 2.00)" (dl:252); class 4 by §1.2 | none | none | claude-tools\|P022\|42 stopped mid-cell (request #4 refused before sending); 8 cells not run (cap): P023 (#1 refused before sending) and P024-P030 never dispatched; T1B:43 to T1B:46 not run, lead words "not run (funds ...)", the study had ended (T1b-ext-run.log:90-93; addon-block.log:21-24; dl:251) |
| Attempts; attempt-2 reruns; key of each attempt | 1 attempt, key 5 | 1 attempt per segment, key 5 | same | same |

Timeouts and cancels: RR-6B 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 84 dispatched requests (all
attempts, cancelled attempts included). T1b-ext P41@6 0, 0, 0 out of 148; P41@12 0, 0, 0 out of 145; P42@6 0, 0, 0 out
of 103.

Balance: RR-6B planned 60 = 42 finished + 0 not run (funds) + 18 not run (cap) + 0 not run (time) + 0 stopped mid-cell +
0 provider-side; partially funded, descriptive only (dl:252). T1b-ext P42@6 planned 30 = 21 finished + 0 + 8 not run
(cap) + 0 + 1 stopped mid-cell + 0; censored (dl:251). T1b-ext P41@6 and P41@12 each: planned 30 = 30 finished + 0 + 0 +
0 + 0 + 0. The cell claude-tools\|P010\|42 had one sent request fail (response.tool_input, checkpoint :96) and is counted
finished.

S4 resolved (lead facts §1-§2, each cited line read by the filler): the extra checkpoint dispatch rows are cost-cap
refusals before sending (`before_sending` true, code `budget.cost`): not sent, not booked, no wire row and no worst_usd.
With them left out, the k-th wire dispatch joins the k-th checkpoint dispatch in both folders. The rc values are three
layers: the frozen binary's rc 3, the driver's stop() exit (9 for RR-6B, 5 for P42@6) and the block's exit (6 and 5).

Results of this lane's registered analysis: RR-1..RR-5 and P3: `docs/lab/research-review-audit/agents-1210b/b95/rr-plan.md`
at 33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e, git-blob sha256
06239836731e6225ebe3ab0dc75f98fd48a0b82198b096323c0bcf2db9128f5b; `agents-1210b/b31/paired_analysis.py` at
ca9194e931bda1fedd29d6e999de179d97757723, git-blob sha256
95e57cafe52f4047a60b1eb1ad93dbfabc8171d1ac091e6312b847c2bef801a3; `agents-1210b/b45/rr_samples.py` at
8bc2ce7b4c9219d357aedda6faf67680f03ed01b, git-blob sha256
0bd4e3cb4d54886d04ca1bf2aa43518004a96baa49148ec08ab2309c1684a836. T1b: `agents-1210b/b95/t1b-plan.md` at
33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e, git-blob sha256
3471f9552eae60756caf844e95d9973cc8b9e4e38666bae114dd9658b190ab70, with `paired_analysis.py` as above. RND RR-6B and
T1b-ext: no analysis file named before T6.

### 1b. Line-specific rules

- **RR-1a / RR-1b** (split by seed 31 then 32): report as one RR-1 line with the split as a process fact (§52).
  Attempt-1 of RR-1a (stopped before send, no spend) is a process fact in its own row (§75). `-segN-copy` folders are
  segments of one cell record, not attempts or samples (§62).
  Allowed: the RR-1 estimate beside T1's, and the pooled T1 + RR-1 estimate (seeds 2, 3, 31, 32) "descriptive only";
  the verdict sentence is exactly "T1 replicated" or "not replicated" per rr §4 criterion. Must say RR-1 is a deliberate
  replication of a seen result (rr §1, §4). Forbidden: any p value, any entry into the registered Holm family (rr §4).
- **RR-2..RR-5:** arm samples only, reported per arm as sensitivity rows beside RC1's own, never replacing them; no
  tests, no p values (rr §4). Disclose dates, post-registration addition, balance rule, drift confounded with sample
  number, one-model/one-effort/one-brief-set scope (rr §4).
- **T1b L1-L6:** segments of a line pool as one line, with the split reported as a process fact (§74). Pairs are
  (prompt, seed, effort) across the @6 and @12 lines (t1b §5). The only verdict sentences are t1b §6's frozen ones:
  "12 supports a default change", "12 still binding", "no gain per USD shown at 12", "12 not cost-effective; 9
  untested", "not supported at high effort", or "not estimable at 12" with the reason (§45.4). High pairs (L5-L6) are a
  replicate, never a decision rule (t1b §5). Provider-refused pairs are excluded and listed, with the sensitivity
  counting them as not accepted (t1b §7). A cut study reports pairs per effort (t1b §7).
- **P3 (RR-6+, seeds 33 onward):** reported as "RR-6+, added after RR started", beside RR-1..RR-5; never pooled into
  RR's registered criterion; a pooled view only as one labelled sensitivity row (p3). Needs its protocol sha and
  deviation item before the first send (§100). A key-3 shortfall in the P3 tail is "not run (funds)" (§89).

Allowed descriptive sentences (frozen ring), filled; the b134 template sentences are replaced by these, and the
sentences L-3 removes are not used:
- Exploratory, not evidence: RR-1 ran 120 cells on key 3 from 12:44 to 14:02 EST on 2026-12-10 (RR-1a, then RR-1b); both segments ended rc 0.
- Exploratory, not evidence: RR-1 billed 27.21 USD (booked 0.00); mean 0.2267 and maximum 0.6095 per cell; C was 369.371478 for each segment.
- Exploratory, not evidence: RR-2 ran 60 cells on key 3 from 19:43 to 19:57 EST; the line ended rc 0.
- Exploratory, not evidence: RR-2 billed 5.52 USD (booked 0.00); mean 0.0921 and maximum 0.1835 per cell; C was 313.963054.
- Exploratory, not evidence: RR-3 ran 30 cells on key 3 from 19:58 to 20:45 EST; 28 ended rc 0 and 2 rc 3 (no failed request; plan.status refused).
- Exploratory, not evidence: RR-3 billed 17.06 USD (booked 0.00); mean 0.5685 and maximum 0.7317 per cell; C was logged per brief, 298.802188 to 315.316412.
- Exploratory, not evidence: RR-4 ran 300 cells on key 3 from 20:45 to 22:32 EST; the line ended rc 0.
- Exploratory, not evidence: RR-4 billed 20.71 USD (booked 0.00); mean 0.0690 and maximum 0.1815 per cell; C was 325.250340.
- Exploratory, not evidence: RR-5 ran 30 cells on key 3 from 22:32 to 23:20 EST; 27 ended rc 0 and 3 rc 3 (no failed request; plan.status refused).
- Exploratory, not evidence: RR-5 billed 16.69 USD (booked 0.00); mean 0.5563 and maximum 0.7382 per cell; C was logged per brief, 336.566160 to 352.613608.
- Exploratory, not evidence: T1b L1 ran 30 cells on key 2 from 09:47 to 10:13 EST; the line ended rc 0. It billed 11.49 USD (booked 0.00); mean 0.3831 and maximum 0.5968 per cell; C was 224.100844.
- Exploratory, not evidence: T1b L3, L4 and L5 each ran 30 cells, L6 seg1-2 20 cells and L6 seg3 10 cells, on key 3 between 17:42 and 19:41 EST; every segment ended rc 0. They billed 11.19, 10.30, 13.67, 10.99 and 4.73 USD (booked 0.00 each); means per cell 0.3731, 0.3432, 0.4557, 0.5493 and 0.4729; maxima 0.7470, 0.6103, 0.6926, 1.0004 and 0.7656.
- Exploratory, not evidence: P3 (RR-6+, added after RR started) ran 240 cells of seeds 33 to 36 in seven segments, on key 3 until the spend refusal at 09:29 EST on 2026-12-11 and on key 5 after it; segment rc and spend are in the table; line total billed 57.30 USD (booked 0.44).
- Exploratory, not evidence: RND RR-6B ran 42 of 60 cells on key 5 from 13:02 to 13:13 EST on 2026-12-11 and ended rc 3 at its cap; it billed 4.04 USD (booked 0.00); mean 0.0961 and maximum 0.2091 per cell.
- Exploratory, not evidence: T1b-ext ran pair 41 at @6 and @12 and pair 42 at @6 on key 5 between 11:19 and 13:02 EST on 2026-12-11; P42@6 seg3 ended rc 3 and pair 42 is censored; the lines billed 10.38, 10.20 and 7.29 USD (booked 0.00).
- Not used: the provider-refused rerun sentence (no provider-refused cell; the one key-3 refusal was a spend refusal, reported in the P3 attempts row) and the truncated-roles sentence (the counts are in the table rows).
Forbidden: comparing frozen-ring lines with O, P1, P2 or P5; reading T1b or RR spend as frozen-build pricing for the
400 USD study without saying so; any rate pooled across T1b lines other than the t1b §5 pair analysis.

Wording check (FR-010; filled at closeout): date EST: 2026-12-11; checker: non-writer check in `lanes/closeout-nonwriter-check.md` (ef9484e8c, of the text at cf8770fee; rechecks of the ranges changed after cf8770fee owed); result: filler's own reading: every sentence is a b134 allowed sentence with the note 001 X-3 prefix, or a plain field value / sentences removed: the b134 template sentences that note 001 L-3 removes, and the ones listed as not used.

## 2. Lane O (status: filled 2026-12-11; non-writer checks owed)

Label: exploratory, not evidence. Template count 25. Facts received: see the Facts received log and the handoff trace
(lead facts commit 1a3856667; ENDED reference `midi/O-run.log:1024`, 15:51:05 EST, lead §0.1 item 2).

Lane O, exploratory, not evidence

| Field | Value |
|---|---|
| Protocol, wrapper, driver, test and order-file shas | protocol `docs/lab/engineering/runs/o-protocol.md` febea772 (main 2ae08d24d, lead report in handoff H3); wrapper o-wrap.sh 56c45c5979ead6aece10fd4e3fb82c4be4aaf48bf1b166298748b985d0d74f50 (O-run.log:4); driver o-run.sh 480fd08e, test o-test.sh 7ba2a832 (main 9ee3c0533, handoff H3); order be395fc4495895641c6acbe8e380b53bc95e078158b7f4b668910a3c744d9616 (O-run.log:4) |
| Build label and binary sha256; key (note 001 L-2) | "optimised build v2 65bcd68d7", binary 128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa (O-run.log:1, :4); key 5 |
| Rows planned / sent, per arm (O, O-min) | 80 planned; 40 O and 40 O-min sent (80 send-end lines, O-run.log:19 to :1022) |
| O-min rows skipped "cap priority for O" | 0: 40 cap-priority checks logged, each "O-min row runs" (first at O-run.log:24) |
| rc 0; rc 3 by failure_code class | O: 33 of 40 rows sent rc 0, 7 of 40 rc 3; O-min: 32 of 40 rc 0, 8 of 40 rc 3 (send-end lines; total "rc 3 stops 15", O-run.log:1024); failure_code class: the 15 rows with plan.status provider_failed are 7 with a failed request, failure_code response.truncated (plan.failure_code response.truncated, failure_kind limit_exceeded), and 8 with no failed request (plan.failure_code provider.max_tokens, failure_kind incomplete) (result.json) |
| Spend billed / booked against cap 305; mean per row; max per cell | billed 48.68, booked 0.00 (48.677600; lead table equal); logged share cap 300.00 (O-run.log:6); mean 0.6085 per row; max 1.3576 (row folder p22_reggae-1_s5_O) |
| R, N_O, Cmax logs; C per row | R 4.500000, N_O 39 to 1, Cmax per check, logged before each O-min row (first O-run.log:24); C logged on each row's key line (first O-run.log:11, C 48.647145) |
| Refusals; reruns as -a2; 429s | 0; 0 (every row attempt a1); 0 |
| Key: key 5 only (keys 3-4 never reached) | key 5 on every row (O-run.log:5 and every send-end line) |
| Start / end EST; ENDED mark; reconciliation line | 2026-12-10 12:37 to 15:51 EST (O-run.log:4, :1024); ENDED O-run.log:1024; reconciliation: the optimised ledger (O, P5, P2 together) is 4.608128 below the wire total, "unreconciled, under review" (lead table 5a) |
| Contention: the other lane's line logged per row | "other lane: frozen MIDI lane in parallel (M6b, then T1b L2, then RR-1a/1b)", logged on each row's send start and send end (162 lines, e.g. O-run.log:12, :1022) |
| Truncated role answers | 15 wire result rows with stop_reason max_tokens (7 of them failure_code response.truncated) |
| Attempts; attempt-2 reruns; key of each attempt (note 001 L-5) | 80 attempts, all attempt 1 (a1), key 5 |

Timeouts and cancels: lane O 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 1322 dispatched requests (all
attempts, cancelled attempts included).

Balance: planned 80 = 80 finished + 0 not run (funds) + 0 not run (cap) + 0 not run (time) + 0 stopped mid-cell + 0
provider-side.

O + P2 pooled sensitivity row, exploratory, not evidence: not computed (settings differ: driver; effort unknown for P2). Lane O:
binary 128b46a9..., model claude-opus-5-5, effort high (`--effort high` on all 80 send lines of O-run.log), driver
o-run.sh 480fd08e, key 5. Lane P2: binary 128b46a9..., model claude-opus-5-5, effort unknown (not in P2-run.log), driver c63e14ec5c3532ab4a4c98994d609de93bca94adac3f89cf64420fcabb5133c3
(`midi/O-ext/P2-run.log:5`), key 5.

- Exploratory, not evidence: O-min is an exploratory tools-off pilot on development briefs.
- Exploratory, not evidence: contention with the frozen MIDI lane, which ran in parallel on every row, is a disclosed limit.

Results of this lane's registered analysis: `docs/lab/research-review-audit/agents-1210b/b95/o-plan.md` at
33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e, git-blob sha256
512e4821aaa6a1f10d0a99841c7699bf92e53815d1990294ca69e2884eaf9601.

Allowed: O vs O-min within lane O exactly as protocol O's analysis defines (§43; protocol O febea772); the rc 3
rate stated "as a property of O's arm settings" (§100, §105). One labelled pooled sensitivity row O + P2 (§99, §101).
Must state: "exploratory tools-off pilot on development briefs" for O-min (§42/§43.5); contention with frozen lines is a
disclosed limit (§64). Forbidden: comparing O with any frozen-ring line, P1 or P5; reading O's rc 3 classes as a model
property; any flag-change counterfactual ("with higher limits O would...").

Wording check (FR-010; filled at closeout): date EST: 2026-12-11; checker: non-writer check in `lanes/closeout-nonwriter-check.md` (ef9484e8c, of the text at cf8770fee; rechecks of the ranges changed after cf8770fee owed); result: filler's own reading: every sentence is a b134 allowed sentence with the note 001 X-3 prefix, or a plain field value / sentences removed: the b134 template sentences that note 001 L-3 removes, and the ones listed as not used.

3. P1 is not a closeout; see `lanes/p1-scale-reference-fields.md` (fixed at 9aeddb55b) and `lanes/p1-scale-reference-fields-deviation-001.md`.

   **P1 and optimised-build identity (added 2026-12-12, RP-717).** These values were only in the rulings and in batch
   records.
   - P1 ran on commit `0a05f7f21fe169c191082f92476e58df2e8f77f4` (branch `k4/p1-stream`), which is the optimised build
     65bcd68d7 plus the p1-stream patch. The patch is `git diff 65bcd68d7 0a05f7f21`: two files, 59 lines added and 9
     removed. In `tests/tools/real_validation.cpp` it adds the stream name "p1" to the allowed list and uses that name
     for the spend ledger, the run lock and the cap file. The other file is its test,
     `tests/qt/test_real_validation_streams.cpp`. It changes no prompt, role, tool, repair or generation code (rulings
     2026-12-10 §90 and §91).
   - P1 binary sha256: `d53f26ae329d548963aaa4c6eaed60e257d7d7fd8557064880e7c071be82421b`, on all 189 P1 rows of
     `docs/lab/claude-code-arm/paired/cell-inventory.tsv`.
   - Owner's build choice: "Optimised build (Rec.)", about 13:51 EST on 2026-12-10 (rulings §85), then "Yes, keep the
     patch" at 14:20 EST (rulings §90 addendum).
   - The optimised-build songs of lanes O, P2 and P5 ran on commit 65bcd68d7 without the patch, binary sha256
     `128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa` (80, 150 and 6 rows in the same table). The T2
     songs ran on the reserve build 8555d5e46, binary sha256
     `44d35cd11ead4e056012c36d917cb5b61024876f9459899afb34dc9b90653ffb` (24 rows).

## 4. P5: five-dollar cost pilot (status: filled 2026-12-11; non-writer checks owed)

Label: exploratory, not evidence. Template count 10. Facts received: see the Facts received log (ENDED reference
`midi-production/P5/P5-run.log:27`, 18:48:04 EST, lead §0.1 item 3).

P5 cost pilot, exploratory, not evidence

| Field | Value |
|---|---|
| Deviation item; label "P5 cost pilot, exploratory, not evidence"; protocol sha; p5-order.txt LF sha | deviation item 56 (dv:295 at 485b9585b, commit beedadd2d); label logged on every row (P5-run.log row key lines, e.g. :9); protocol `docs/lab/engineering/runs/p5-protocol.md` 6b5b274e (main beedadd2d, handoff H3); order f2b3e1f1ab5cafef805bb0cb046411e56db6402441cdfac9f9b1aeeea02c140c (P5-run.log:1, :7) |
| Build sha on every row; binary path | 65bcd68d7, binary 128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa on all 6 rows (`midi-production/P5/index.csv` rows 1-6); binary path: unknown (lead: no checkable citation) |
| Brief list: dev-fixture paths and sha256 | main-01 1fd725861729844728cb191d0e3911d6b21b1cde525d1ed4770174cdca1479e6; main-10 1a37b533241a64915adb746de12e2fc2eb966fb4dc53827331969b658b6d4cc0; main-16 aa31c3b6abb6aa4a718415c0a622187aa41ddfe787d5e2bf9bbf309d4f9ab5da (index.csv); fixture paths: unknown (lead: no checkable citation) |
| Rows sent per arm (tool-use route / without), fixed order | 3 tool-use (T) and 3 without (N), in order T, N, N, T, T, N (index.csv rows 1-6) |
| Per row: tokens, USD, wall time, counts, retries, repairs, role outcomes, fallback counts | table below |
| Sub-cap: C = S + min(W, 5.00 - pilot spend); before/after S per row | C 53.667600 on every row; S before and after per row in the table below (P5-run.log row key and send-end lines) |
| Total spend vs 5.00; refusal (stops P5, no key switch) | billed 3.80, booked 0.00 (3.801628; lead table equal) against 5.00; no refusal |
| MG-1101 probe | not run ("no entry point in any built binary"), 0.01 held (P5-run.log:27) |
| Start / end EST; O ENDED reference before first send; ENDED mark | attempt 1 started 18:20 and stopped before any send (P5-run.log:1-6; P5-lead.log:2); attempt 2 started 18:34 (P5-run.log:7), first send 18:34 (:10); ENDED 18:48 (P5-run.log:27); O ENDED 15:51 (O-run.log:1024) before the first send |
| Attempts; attempt-2 reruns; key of each attempt (note 001 L-5) | lane attempt 1 (driver 3364ef1f..., 18:20, dry run refused, nothing sent) and lane attempt 2 (driver dd9ba63ca577b49ff94b96fcf9eb099b68d09b6770b8abcaf8289be84af5b6b1); every row sent once, key 5. Class of lane attempt 1: same run (item P5-A, closed by the owner's ruling below) |

P5 per-row table, exploratory, not evidence (tokens, calls and tool calls from each row's wire log, which equal the
lead's index.csv; costs from the optimised build, not frozen-build costs)

| Row | Arm | Brief | Input tokens | Output tokens | Cache read / write | Billed USD | Booked USD | Wall time s | Requests | Tool calls | Repairs | Retries; role outcomes; fallback counts | S before -> after |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | T | main-01 | 181426 | 15250 | 0 / 0 | 1.0307 | 0.0000 | 168 | 33 | 47 | 0 | 0 retries; generation completed, plan proposed, 0 refused proposals; tool.loop_limit 3 (rhythmic_analyst, music_theorist, transition_specialist); 0 max_tokens; fallback 0 | 48.677600 -> 49.708304 |
| 2 | N | main-01 | 10111 | 8961 | 0 / 0 | 0.2197 | 0.0000 | 84 | 7 | 0 | 0 | 0; completed, proposed, 0 refused; tool.loop_limit 0; 0 max_tokens; fallback 0 | 49.708304 -> 49.927968 |
| 3 | N | main-10 | 11058 | 9471 | 0 / 0 | 0.2337 | 0.0000 | 94 | 7 | 0 | 0 | 0; completed, proposed, 0 refused; tool.loop_limit 0; 0 max_tokens; fallback 0 | 49.927968 -> 50.161620 |
| 4 | T | main-10 | 166015 | 15835 | 0 / 0 | 0.9808 | 0.0000 | 171 | 31 | 46 | 0 | 0; completed, proposed, 0 refused; tool.loop_limit 2 (harmonic_analyst, transition_specialist); 0 max_tokens; fallback 0 | 50.161620 -> 51.142380 |
| 5 | T | main-16 | 197343 | 15034 | 0 / 0 | 1.0901 | 0.0000 | 149 | 33 | 50 | 0 | 0; completed, proposed, 0 refused; tool.loop_limit 2 (music_theorist, transition_specialist); 0 max_tokens; fallback 0 | 51.142380 -> 52.232432 |
| 6 | N | main-16 | 11469 | 10046 | 0 / 0 | 0.2468 | 0.0000 | 96 | 7 | 0 | 0 | 0; completed, proposed, 0 refused; tool.loop_limit 0; 0 max_tokens; fallback 0 | 52.232432 -> 52.479228 |

Repairs are the lead's index.csv `repairs` column (the field line names result.json `plan.attempt`, which was not
read). Wall time is first dispatch `utc` to last result `utc` of the row's wire log, in whole seconds.

Timeouts and cancels: P5 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 118 dispatched requests (all
attempts, cancelled attempts included).

Balance: planned 6 = 6 finished + 0 not run (funds) + 0 not run (cap) + 0 not run (time) + 0 stopped mid-cell + 0
provider-side.

Per-row retries, outcomes and fallbacks: each row's result.json (one line, so :1): transport_attempts_delta equals
wire.sends (0 retries), plan.provenance.attempts 1, repair_passes_used 0, generation.status completed, plan.status
proposed, generation.proposals.refused 0, generation.tool_loop_failures as listed (7, all tool.loop_limit, T arm only),
stop_reason end_turn or tool_use only, plan.offline_fallback_used false and fallbackReason empty (lead facts §5, checked
by the filler on all 6 files).

Item P5-A (closed 2026-12-11): lane attempt 1 sent nothing and the rows were started again on the same key with a
changed driver (P5-lead.log:2, 18:34:44). Owner ruling, relayed verbatim by the PM (asked about 15:50 EST 2026-12-11;
`specs/rp-207-exploratory-lane-closeout-reports/handoff.md:958`, decision log): "yes, count it as the same run". A same-key restart after a first attempt that sent nothing counts as the same run
under note 002 §1.7, so the 6 rows keep their class (finished), not class 4.

Results of this lane's registered analysis: none. P5 has no separate analysis file; its section reports counts and USD
only (waiting step 3, research lead confirmation, `lanes/waiting-steps-lead-confirmations.md` at cd9f4eb30).

Allowed: per-song token and cost distributions as pricing input for F0b-4 (C, U, W) only, with the caveat "costs from
the optimised build, not frozen-build costs" (§80.6, §82 caveat). Forbidden: any musical metric; any comparison of the
two arms (cost and process fields shown side by side are not compared or tested, §80.5); pooling with O or any study;
using P5 to tune prompts, tools, ceilings, repair rules or the endpoint (§80.6); any MG-1101 claim beyond field
conformance.

Wording check (FR-010; filled at closeout): date EST: 2026-12-11; checker: non-writer check in `lanes/closeout-nonwriter-check.md` (ef9484e8c, of the text at cf8770fee; rechecks of the ranges changed after cf8770fee owed); result: filler's own reading: every sentence is a b134 allowed sentence with the note 001 X-3 prefix, or a plain field value / sentences removed: the b134 template sentences that note 001 L-3 removes, and the ones listed as not used.

## 5. P2: O extension (status: filled 2026-12-11; non-writer checks owed)

Label: exploratory, not evidence. Template count 9. Facts received: see the Facts received log (ENDED reference
`midi/O-ext/P2-run.log:517`, 23:58:30 EST, lead §0.1 item 4). Log lines below are `midi/O-ext/P2-run.log`; per-row rc,
key and binary come from the lead's row ledger `midi/O-ext/index.csv` (both at MidiGenesis-out 25b624862).

O-ext, added after O started, exploratory, not evidence

| Field | Value |
|---|---|
| Label "O-ext, added after O started"; deviation item(s); owner words for batch 03 (17:38 EST) | label as written; deviation item 58 (dv:301, mirrored at dl:217-218, at 485b9585b); owner words for batch 03: 17:38 EST 2026-12-10 'Yes, run batch 03' and 17:41 'GO on P5, then P2 (Rec.)', then 18:22 'Use P1's $2 rule (Rec.)', confirmed in the lead session ~18:30 'Yes, P1's rule (Recommended)' (dv:302 and dl:218, the Approval bullet; no lane-log line records the 17:38 words); the driver logs "P2 line 90.00 USD (60.00 + batch 03, batches 01 02 03)" (:5) |
| Build label and binary sha256; key (note 001 L-2) | build 65bcd68d7, binary 128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa (:5; index.csv all 150 rows); key 5 |
| Brief files per batch: path, sha256, line count; 5-brief re-read done; no-overlap hash check | p2-batch-01.txt f896d07596affc643ffce69f4db39088ccdc902019aa68525dbe32bb08fa10c2; p2-batch-02.txt ed2b1ef9ce00375f345a2dd83f224d249b7213fcaf84a51fab89da8d4e59ab79; p2-batch-03.txt 35b757fe37956052eb6bc5d163b4e04afecd2a4bfdb6de975d02ec1c857ea475, each "verified (MANIFEST and protocol)" (:1-3); line counts 25 each (p2-order.txt 151 lines, index.csv 151 = header + 150 rows; lead facts §4, counted by the filler); the 5-brief re-read: unknown (lead: no checkable citation); no-overlap check: 75 P2 briefs against 375 registered or sealed brief texts, 0 overlaps, 0 duplicates (:4) |
| P5 ENDED reference before first send | P5 ENDED 18:48:04 (`midi-production/P5/P5-run.log:27`) before P2's first send 18:49:05 (:9) |
| Pairs and rows sent per batch (01, 02, 03) and per arm (O, O-min) | batch 01: 25 pairs, 25 O and 25 O-min rows; batch 02: the same; batch 03: the same; line 75 pairs, 150 rows (75 O, 75 O-min) |
| rc 0; rc 3 by failure_code class, per batch | batch 01: O 15 of 25 rows sent rc 0, 10 of 25 rc 3; O-min 19 of 25 rc 0, 6 of 25 rc 3. Batch 02: O 16 of 25 rc 0, 9 of 25 rc 3; O-min 16 of 25 rc 0, 9 of 25 rc 3. Batch 03: O 13 of 25 rc 0, 12 of 25 rc 3; O-min 14 of 25 rc 0, 11 of 25 rc 3. Line: O 44 of 75 rc 0, 31 of 75 rc 3; O-min 49 of 75 rc 0, 26 of 75 rc 3. failure_code class: the 57 rows with plan.status provider_failed are 18 with a failed request, failure_code response.truncated (plan.failure_code response.truncated, failure_kind limit_exceeded), and 39 with no failed request (plan.failure_code provider.max_tokens, failure_kind incomplete) (result.json) |
| Spend billed / booked; line 60.00 + batch 03 booked; C at batch 03 start; mean per row; max per cell | billed 76.15, booked 0.00 (76.153100; lead table and index.csv `charged_usd` equal); per batch billed 25.59, 26.67, 23.89, booked 0.00 each; line 90.00 = 60.00 + batch 03 (:5); C at batch 03 start 142.479228 (:343); mean 0.5077 per row; max 1.5302 (row folder p48_p2-048_s1_O) |
| Refusals; reruns; key: key 5 only, never switched | 0 refusals; 0 reruns (150 rows, each "attempt 1 key key-5"); key 5 only, never switched |
| Start / end EST per batch; pauses | batch 01 18:49 to 20:35 (:7, :173); batch 02 20:35 to 22:17 (:174, :341); batch 03 22:18 to 23:58 (:343, :516); ENDED 23:58 (:517); no pause logged |
| Truncated role answers | 59 wire result rows with stop_reason max_tokens (18 of them failure_code response.truncated) |
| Attempts; attempt-2 reruns; key of each attempt (note 001 L-5) | 150 attempts, all attempt 1, key 5 |

Timeouts and cancels: P2 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 1859 dispatched requests (all
attempts, cancelled attempts included).

Balance: planned 150 = 150 finished + 0 not run (funds) + 0 not run (cap) + 0 not run (time) + 0 stopped mid-cell + 0
provider-side (per batch 50 = 50 + 0 + 0 + 0 + 0 + 0).

The one pooled O + P2 row is in section 2: not computed (settings differ: driver; effort unknown for P2).

Results of this lane's registered analysis: `docs/lab/research-review-audit/agents-1210b/b95/o-plan.md` at
33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e, git-blob sha256
512e4821aaa6a1f10d0a99841c7699bf92e53815d1990294ca69e2884eaf9601, applied to P2 rows apart from O.

Allowed: P2 reported apart from O; O vs O-min within P2 exactly as protocol O's analysis; the rc 3 rate "as a property
of the arm definitions" (§100); exactly one labelled pooled sensitivity row with O (§99, §101).
Forbidden: pooling P2 into O's primary; more than one pooled row; "F vs O" wording (no F arm, §99a); any comparison with
P1, P5 or frozen lines; reading batch 03 as a separate design (it is the same protocol, §101).

Wording check (FR-010; filled at closeout): date EST: 2026-12-11; checker: non-writer check in `lanes/closeout-nonwriter-check.md` (ef9484e8c, of the text at cf8770fee; rechecks of the ranges changed after cf8770fee owed); result: filler's own reading: every sentence is a b134 allowed sentence with the note 001 X-3 prefix, or a plain field value / sentences removed: the b134 template sentences that note 001 L-3 removes, and the ones listed as not used.

## 6. T1b L2 (status: filled 2026-12-11; non-writer checks owed)

Label: exploratory, not evidence. Template count 16. Facts received: see the Facts received log (ENDED reference
`midi/T1b-run.log:52`, 14:37:00 EST). Log lines below are `midi/T1b-run.log` at MidiGenesis-out 25b624862.

T1b L2, exploratory, not evidence

| Field | Value |
|---|---|
| Segments seg1-seg3: P-ranges; boundaries fixed before first send with run-script sha | seg1 P001-P010, seg2 P011-P020, seg3 P021-P030; fixed 14:08:34, before the first send 14:08:36 (:21, :25); segments file sha256 980e6c1b010795f04df48d51f782121cdb077ef4ee2f3c6662168f67fcb1c6fe (:21) |
| Wrapper mw5.3 sha; t1bseg sha and test result; blocked-case fix sha | mw5.3 c14bdabc3aa73ac1c2acdb65354c246b747987764b7042a88213ae75e4029ada (:14, :25); t1bseg.sh fc929de105f37df4ef0fb17090e5bb906709870a541d82ef48a02581e138f733 with mock t1bseg-test.sh 17/17 (:14); blocked-case fix t1bseg.sh 0266fca50e89a5090e4ce6c322986d65225c2e4aba9d45882047ef08812f4cf2 (:17) |
| Per segment: dry-run W, share check, C (with exact study spend to six decimals) | seg1 W 214.841400, C 224.100844, study spend 25.091624 (:24); seg2 W 214.841520, C 224.100844, study spend 28.967480 (:35); seg3 W 214.840320, C 224.100844, study spend 33.491004 (:46); share check: committed + W vs cap 400.00 OK and credit gate PASS each (seg1 :22-23) |
| Per segment: start / end EST, rc, spend; process result file | seg1 14:08 to 14:17, rc 0, spend 3.875856 (engineering S 129.192468 -> 133.068324, :24, :26), T1b-L2-seg1-a1-result.json; seg2 14:18 to 14:27, rc 0, spend 4.523524 (S -> 137.591848, :35, :37), T1b-L2-seg2-a1-result.json; seg3 14:28 to 14:37, rc 0, spend 3.795256 (S -> 141.387104, :46, :48), T1b-L2-seg3-a1-result.json |
| Pooled cells.jsonl: rows, distinct cells (must be 30) | 30 cells (the lead's pooled line, :50); rows and distinct cells were not counted from cells.jsonl (not opened); the wire join gives 30 distinct cells |
| Line total billed / booked; mean per cell; max per cell | billed 12.19, booked 0.00 (12.194636; lead table equal); mean 0.4065; max 0.7085 (claude-tools\|P018\|4) |
| Pause rule: any cell > 6.00 and GO files T1b-GO-L2-seg<k> | no cell above 6.00 (tail alarms 0 per segment, :29, :40, :51); GO files: research GOs logged at :20, :32 and :43; GO file names unknown (lead: no checkable citation) |
| Run-lock blocked events (operational, never not_run) | 12:50:32 seg1 dry run blocked by the run lock while RR-1a attempt 2 was sending, nothing sent (:15-16) |
| Truncated role answers | 0 |
| Key and settings (rules file §6) | key 3 (lead table); model claude-opus-5-5; effort medium (:25, :36, :47); binary 379ee276 (lead facts §3); the three segments share binary, model, effort, driver and key |
| Attempts; attempt-2 reruns; key of each attempt (note 001 L-5) | 1 attempt per segment (a1), key 3; the 12:38:34 and 12:50:32 refusals were dry runs with nothing sent (:12, :15) |

Timeouts and cancels: T1b L2 0 timeouts, 0 stream idle, 0 cancelled (host reboot), out of 167 dispatched requests (all
attempts, cancelled attempts included).

Balance: planned 30 = 30 finished + 0 not run (funds) + 0 not run (cap) + 0 not run (time) + 0 stopped mid-cell + 0
provider-side (per segment 10 = 10 + 0 + 0 + 0 + 0 + 0).

- Exploratory, not evidence: T1b L2 ran in three segments under §74; the analysis pools them as one line.
- Exploratory, not evidence: T1b L2 ran 30 cells on key 3 from 14:08 to 14:37 EST on 2026-12-10; every segment ended rc 0. It billed 12.19 USD (booked 0.00); mean 0.4065 and maximum 0.7085 per cell; C was 224.100844 for each segment.

Results of this lane's registered analysis: `docs/lab/research-review-audit/agents-1210b/b95/t1b-plan.md` at
33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e, git-blob sha256
3471f9552eae60756caf844e95d9973cc8b9e4e38666bae114dd9658b190ab70; `agents-1210b/b31/paired_analysis.py` at
ca9194e931bda1fedd29d6e999de179d97757723, git-blob sha256
95e57cafe52f4047a60b1eb1ad93dbfabc8171d1ac091e6312b847c2bef801a3.

Allowed: "T1b L2 ran in three segments under §74; the analysis pools them as one line", plus the §1a sentences. L2 is
the @12 partner of L1 for the medium pairs at seed 4 (t1b §3); any pair result appears only in the T1b analysis under
t1b §5-§6, not in this closeout. Forbidden: a per-segment acceptance rate or segment-vs-segment comparison (segments are
one line, §74); any verdict before all six lines or a cut is reported (t1b §6-§7).

Wording check (FR-010; filled at closeout): date EST: 2026-12-11; checker: non-writer check in `lanes/closeout-nonwriter-check.md` (ef9484e8c, of the text at cf8770fee; rechecks of the ranges changed after cf8770fee owed); result: filler's own reading: every sentence is a b134 allowed sentence with the note 001 X-3 prefix, or a plain field value / sentences removed: the b134 template sentences that note 001 L-3 removes, and the ones listed as not used.

## Facts received log (all lanes)

Every lead fact used above is either a lead log line cited by path:line at MidiGenesis-out 25b6248625f9d0e9ff1cd965a92186b25fce9f55 (shared rule §1.3 form 1; each file's sha256 is in the first-seen lines of `specs/rp-207-exploratory-lane-closeout-reports/handoff.md`) or the lead's per-key table and messages of 2026-12-11 ~14:40 and ~15:00 EST, copied word for word into that handoff (form 2, commit 1a3856667).

| Lane / instance | ENDED reference | Field | Value | Lead citation (time EST or path:line) |
|---|---|---|---|---|
| Frozen ring (RR-1..RR-5, T1b L1-L6, P3, RR-6B, T1b-ext) | ring lane closed 2026-12-11 13:13:32 EST | lane end | closed | `midi/addon-block.log:26`; lead §0.1 item 10 (handoff, 1a3856667) |
| Frozen ring | | key switch | key 3 to key 5 at 2026-12-11 09:29 EST, spend refusal on claude-direct-mgl\|P017\|34 #2 | lead §0.1 item 6; room.log:660, :662; wire key_ring event in rc1-supp/RRX/P3-34/wire.jsonl; dl:240 |
| Frozen ring | | pauses | host reboot 2026-12-11 00:30 to 09:09 EST; planned host reboot (cancelled) 09:48 to 09:58 EST | room.log:655, :674; dl:235, :239 |
| Lane O | 2026-12-10 15:51:05 EST | lane end | rows 1..80 END | `midi/O-run.log:1024`; lead §0.1 item 2 |
| P5 | 2026-12-10 18:48:04 EST | lane end | ENDED | `midi-production/P5/P5-run.log:27`; lead §0.1 item 3 |
| P2 | 2026-12-10 23:58:30 EST | lane end | ENDED | `midi/O-ext/P2-run.log:517`; lead §0.1 item 4 |
| T1b L2 | 2026-12-10 14:37:00 EST | line end | END (3 segments) | `midi/T1b-run.log:52` |
| All keys 3-5 | | spend refusals | only claude-direct-mgl\|P017\|34 #2 on key 3 | lead message ~14:40 EST; lead §0.1 item 11 |
| Key 5 optimised (O, P5, P2) | | reconciliation | ledger 124.024200 vs wire 128.632328: 4.608128 unreconciled, under review | lead table 5a (handoff) |
| Key 3 (ring lines on key 3) | | reconciliation | 1.793488 of ledger-vs-wire gap unexplained, unreconciled, under review | lead table, key 3; lead message ~15:00 EST |
| Frozen ring, O, P5, P2 | | binary, driver and wrapper shas; RR-6B and P42@6 joins and rc layers; P2 batch 03 words and line counts; P5 retries, outcomes, fallbacks; result.json failure and truncation fields | as filled above; X38/dry2 binary and rr.sh at RR-1a time unsourced | lead facts file `C:/GIT/MidiGenesis-tmp/s163-closeout-facts.md` sha256 c8f39c8322c77ebd7247295b88c2681fcb400e285367daf96a09daa14b3ac789 (2026-12-11 ~15:20 EST; every cited line read by the filler, trace in the handoff) |
| RR-1 (R-A), P5 (P5-A) | | class of a same-key restart after a first attempt that sent nothing | same run (note 002 §1.7); RR-1a 60 cells and P5 6 rows keep their class | owner ruling relayed verbatim by the PM, asked about 15:50 EST 2026-12-11: "yes, count it as the same run" (`specs/rp-207-exploratory-lane-closeout-reports/handoff.md:958`, decision log) |
