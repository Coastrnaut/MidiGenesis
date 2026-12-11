# B53: T6 paperwork drafts for conditions C8, C11, C12 and C19 (2026-12-10, about 12:00 EST)

Doc-only research agent. Time from plain `date`: Thu Dec 10 11:59 EST 2026. Written on `research/paper` (HEAD
bd650a915 when read). Nothing was built, run, spent, committed or edited except this file. No holdout path was opened,
listed or searched; every listing was filtered with `grep -iv holdout`. Under MidiGenesis-out only process records were
read (sha256 and parts files, spend-total JSON and text, end-check files, room.log and run-log process lines). No
result, analysis, song or outcome field was read, and every grep was filtered with `grep -v -i result`.

Inputs: B49 (`agents-1210b/b49-t6-status-snapshot.md`, §4 rows C8, C11, C12, C19); B21 (`agents-1210b/b21-t6-paperwork.md`
§1); B28 (`agents-1210b/b28-rp031-stage1-wire-sum.md`); REG = `rc1-disclosure-register.md` (a6729d355, sha256
9d96be29...b212); BLK = `rc1-supplement-block-checks.md` (d18586c67, sha256 3665bc90...1acbf); RUL =
`rulings-2026-12-10.md` (d18586c67, sha256 c285cb64...9a0b); DEV = `git show origin/main:docs/lab/paper/deviations.md`
(origin/main 1c5fcbf2a, file last changed ca639d7ac, sha256 81fc82a8...cbe3). OUT = `C:/GIT/MidiGenesis-out`, HEAD =
origin/main = **2b0788763** (11:56:23 EST). Each OUT file cited below is tracked at 2b0788763 with the same bytes as on
disk, unless marked otherwise.

New since B49 (process only): the 11:56 backup 2b0788763 now tracks `rc1/offline/exec2-experiments/` (12,409 files)
and `E52-r2/bundle-manifest.json`. That closes the tracking half of B49 C9 and §3 item 7 (the E-02 recopy question
stays with the lead).

---

## 1. C8: E32-r2 bundle exclusion and storage note (closes REG open item 4, item 23)

**Target file:** `docs/lab/research-review-audit/rc1-disclosure-register.md`. Append under item 23 as a status
update, and change open item 4 in "Still open after this addendum" to closed. Facts checked now:

- `OUT/rc1/offline/E32-r2/bundle.zip`: 375,654,142 bytes; sha256 re-hashed by research 11:57 EST =
  `4ff48fcd18fa7f848d90281015cbd48bdaed6e514da0eff852037b9e919e9eef`, equal to the recorded value.
- `E32-r2/bundle.zip.sha256` (tracked since OUT 5d4fef48b, 08:53:53 EST; file sha256 bce99afd...a52b) records the
  sha256, the byte count, mtime 2026-12-10 01:07:45 EST, and "not in git ... kept on disk at this path and excluded
  locally (lead, 2026-12-10)".
- `E32-r2/bundle.zip.parts.sha256` (tracked; file sha256 6384b538...1080) lists 4 tracked parts: part-00, -01, -02 at
  94,371,840 bytes each and part-03 at 92,538,622 bytes. Their sum is 375,654,142 bytes, equal to the whole. It also
  gives the rejoin rule (`cat bundle.zip.part-* > bundle.zip`, then check the whole sha256).
- `.git/info/exclude` line 7 excludes the whole zip (lines 8-10 do the same for E08-r2, E03-r2 and E52-r2).
- A second on-disk copy exists at `C:/GIT/MidiGenesis-evidence-large/rc1/offline/E32-r2/` (the lead's backup loop
  folder; listed only, not hashed).
- E52-r2's bundle follows the same route: 147,566,147 bytes, sha256 re-hashed `473bea03...e434` equal to its
  `bundle.zip.sha256` (file sha256 01965c31...16b7); 2 tracked parts (94,371,840 + 53,194,307 bytes) in
  `bundle.zip.parts.sha256` (file sha256 81b0a0f6...03d6).

Append-ready text:

```
    - **Update (research, 2026-12-10 about 12:00 EST, agents-1210b/b53 §1):** storage route stated; item closed.
      The whole `rc1/offline/E32-r2/bundle.zip` (375,654,142 bytes, sha256
      4ff48fcd18fa7f848d90281015cbd48bdaed6e514da0eff852037b9e919e9eef, re-hashed by research: equal) is excluded
      from MidiGenesis-out by `.git/info/exclude` because it is over GitHub's 100 MB file limit. Its byte-exact content
      is in git as 4 tracked parts (`bundle.zip.part-00` to `-03`, 94,371,840 x 3 + 92,538,622 = 375,654,142 bytes),
      each with its sha256 in the tracked `bundle.zip.parts.sha256`; the tracked `bundle.zip.sha256` records the whole
      file's sha256, size and mtime (01:07:45 EST) and the exclusion. Rejoin: `cat bundle.zip.part-* > bundle.zip` in
      name order, then compare the whole sha256. The whole file is also kept on disk at its run path and in the lead's
      backup folder C:/GIT/MidiGenesis-evidence-large/rc1/offline/E32-r2/. Tracked at MidiGenesis-out 2b0788763 (sha
      files since 5d4fef48b). E52-r2's bundle uses the same route (147,566,147 bytes, sha256 473bea03…e434, 2 parts),
      as do E03-r2 and E08-r2 (item 40). E32 stays recorded not_run (analysis_error); its record does not rest on the
      bundle. The MG-1031 sweep scans the whole zip (or the rejoined parts) inside the archive (§19).
    - **Status:** closed.
```

In "Still open after this addendum", replace open 4 with:

```
4. ~~E32-r2 bundle.zip sha256 and storage place outside the repository, or an exclusion note (item 23).~~ Closed
   2026-12-10 (item 23 update, agents-1210b/b53 §1): sha256 in the tracked index, whole file excluded, content
   tracked as 4 hashed parts, on-disk copies named.
```

and the count line becomes "Open: 7 (5 carried from b8, 2 new; open 4 closed by the item 23 update, open 8 by §50)".

For T6 item 2 (B21 §2): "E32-r2/bundle.zip: sha256 4ff48fcd…9eef in the index, file kept outside git at
MidiGenesis-out/rc1/offline/E32-r2/bundle.zip (and the lead's evidence-large copy), content tracked as 4 hashed parts."

---

## 2. C11: XC-08 / T6-3 spend snapshot as of 11:53 EST

**Target file:** BLK (`rc1-supplement-block-checks.md`), inside the "## Record" section of §3 below, replacing B21's
"XC-08 snapshot" line. The evidence half is unchanged from B21 and B28; the "now" half is new.

### 2.1 Sources

| Ref | File (OUT, tracked at 2b0788763) | Time (EST) | sha256 |
|---|---|---|---|
| S-now | `midi/M6a/after-lofi-1-s8.json` (frozen-build spend-total, after a MIDI M6a song) | 12-10 11:53:04 | 3db77aa87f623f9482b72e5dc4c19f9b287e2b9abb954e4482a99f026cea2e3e |
| S-T2 | `midi/T2/after-24-a2.json` (reserve-build spend-total, after T2 row 24 attempt 2) | 12-10 11:49:51 | 71e4eeb058346a3acbf608bdf0ce5ca70d6ca8a6326490f6b6db9d80d17ec95c |
| S-R6 | `rc1-supp/R6-C4-P015-spend-after.json` (and `.txt`, 7faab742...86d1) | 12-10 06:23 | 90f353cef7497aae00513a9b88e2a71d50fe830fa8624fd9f631cfe9d28b1361 |
| K1 | `rc1-supp/R1-B2B4.txt` line 64 (rollover line) | 12-09 22:36 | 6f734fec4ec7e3e11c930f004b03c3996ab41778ea32f48e3daa0976803c3319 |
| K2 | `midi/T2-run.log` line 116 (lead disclosure, key-2 cap) | 12-10 10:55:37 | 1f87c38589ea2723f293d115c2ea5245ffbfaf993af06a163b40d42ecfb788db (file still growing; hash as read 11:58) |
| E | `rc1-supp/endcheck-summary.txt` | 12-10 08:54 | 54529eef3bb367976fe022cc034e9fe6096869ad951f65be76abb0b13a246b23 |
| W1 | B28 (stage 1 wire sum, from `rp031/stage1/*/wire.jsonl`); `00-spend-total.txt` ae237bb3...32a0, `04-c-P006-spend-after.txt` 8369f7b2...e28b | 12-09 | (B28 file on research/paper) |
| A2 | `agents-1210/a2-xc04-05-reconciliation.md`, adopted by RUL §20.2 (stage 2 and R-1..R-6 wire sums) | 12-10 | (research/paper) |

### 2.2 Figures

Per share (S-now, except reserve from S-T2):

| Share | Cap | Spent | Reserved | Remaining | Source |
|---|---|---|---|---|---|
| Research | 500.00 | 219.371478 | 0.137250 | 280.628522 | S-now = S-T2 = S-R6: unchanged since R-6's end (no RR line has sent yet, RUL 52) |
| Engineering | 400.00 | 116.212772 | 0.000000 | 283.787228 | S-now (S-T2 at 11:49:51: 115.593576; rise 0.619196 = ring rise, one M6a song) |
| Reserve | 100.00 | 23.534042 | 0.000000 | 76.465958 | S-T2 only (see note a) |

Key ring (S-now): 5 live keys, active key-3, rollovers 2, ring spent 346.397344, ring reserved 0.147432, combined
346.544776 of 1000.00 (remaining 653.455224); opening balance 91.711733 outside the cap; hard stop 2026-12-12 23:59 EST.

Per key:

| Key | Ring spent | Status | Source |
|---|---|---|---|
| key-1 | 135.753128 | rolled to key-2 at R-1 P022 s2 (credit_exhausted, usage-limit 400, not resent) | K1 |
| key-2 | 192.399724 (+ reserved 0.016832) | capped at 192.42 after the T2 credit-balance 400s; rolled to key-3 | K2; RUL §32 |
| key-3 | 18.244492 (derived) | active | S-now ring spent minus key-1 and key-2; assumes key-4 and key-5 at 0 in this ring (rollovers 2) |
| key-4 | not sourced (0 by the rollover count) | not yet used by this ring | - |
| key-5 | not sourced | lane O's separate v2 key ring (RUL §33, §43); not in S-now | - |

Evidence-line wire sums (`charged_usd`, unchanged since R-6): RP-031 stage 1 9.235848 (W1: 228 dispatched, 228
results, 228 ok; delta minus wire 0.000000 in all 8 run folders); stage 2 61.840040; R-1 8.584376; R-2 6.619792; R-3
16.867320; R-4 28.353344; R-5 20.195320; R-6 8.354504 (A2). R-1..R-6 88.974656 against 308.20 + 50. Stage 1 + stage 2
+ R-1..R-6 = 160.050544 = research spent 219.371478 - 59.320934 (pre-stage-1 value, `00-spend-total.txt`); difference
0.000000.

Notes:

- (a) **The two spend-total views differ on the reserve share.** The frozen-build view (S-now) prints "share
  reserve: 100.000000 USD (owner-only; no flag selects it)" with no spent figure, so its `shares_spent_usd` (335.584250)
  leaves out the reserve. The reserve-build view (S-T2) shows reserve spent 23.534042. Research and engineering agree
  in both. Use S-T2 (or a later reserve-build spend-total) for the reserve share. For the lead: confirm this is the
  frozen binary's display only.
- (b) **Share sum vs ring, not reconciled here.** In S-T2, all shares spent 358.499096 against ring spent + reserved
  345.925580: shares exceed the ring by 12.573516. Known parts from the rulings: the pre-stage-1 gap 0.223398 (B28),
  the evidence-lane growth 1.752356 (RUL §20.5), and the T2 refusals booked at worst case and never billed, about 4.20
  (RUL §31 (c)). About 6.40 is not explained by any file read here (probably MIDI-lane failed or truncated results
  booked to the shares and not to the ring, as in §20.5). It is outside the evidence lines and does not affect XC-08's
  evidence half. For the lead: list the remaining items for the MIDI lane's reconciliation.
- (c) The ring figures understate provider billing by the §20.5 class, so the key-credit gate uses share spent (RUL
  §20.5). Ledger caps are not account balances (CLAUDE.md, paid key switching).

Append-ready line (replaces B21's XC-08 snapshot line):

```
XC-08 snapshot | evidence half at R-6 end, 2026-12-10 06:23:03 EST (R6-C4-P015-spend-after.json, sha256 90f353ce…1361): research spent 219.371478, reserved 0.137250 (pre-stage-1 holds, §24) | wire-log charged_usd per evidence line: RP-031 stage 1 9.235848 (spent 59.320934 -> 68.556782, delta = wire, 228/228/228, 0 without result, 0 uncertain not resent; agents-1210b/b28) | stage 2 61.840040 | R-1 8.584376 | R-2 6.619792 | R-3 16.867320 | R-4 28.353344 | R-5 20.195320 | R-6 8.354504 (A2, §20.2) | R-1..R-6 88.974656 against 308.20 + 50 | stage 1 + stage 2 + R-1..R-6 = 160.050544 = 219.371478 - 59.320934 | delta minus wire 0.000000 on every block and run folder | equal to spend-total: yes | now (2026-12-10 11:53:04 EST, MidiGenesis-out 2b0788763, midi/M6a/after-lofi-1-s8.json sha256 3db77aa8…2e3e): research unchanged at 219.371478 / 0.137250, engineering 116.212772, reserve 23.534042 (reserve-build view midi/T2/after-24-a2.json 11:49:51, sha256 71e4eeb0…c95c), ring spent 346.397344 reserved 0.147432, active key-3, rollovers 2 (key-1 135.753128 at R-1 P022 s2; key-2 192.399724, capped 192.42 at 10:55) | MIDI lane (engineering and reserve shares; released research room after 08:22:19 EST, labelled not evidence), RR, T1b, T2 and O kept apart; RR has not sent | research 2026-12-__ __:__ EST
```

---

## 3. C12: BLK record for XC-02a/b/c, XC-03 and XC-38 (B21 §1, updated)

**Target file:** BLK (`rc1-supplement-block-checks.md`), new section at the end, one commit. BLK has no "## Record"
section yet (checked at d18586c67). Changes from B21 §1: the XC-08 line is replaced by §2 above; an optional stage 1
line is added from B28; blanks are filled where a process record exists.

Two blanks cannot be filled as B21 framed them:

- **index.csv sha256 per block.** `OUT/rc1-supp/songs/index.csv` is one cumulative index for all of R-1..R-6, first
  committed at 235d633fa (08:48:30 EST 12-10; the 01:07-08:38 backups never pushed, REG item 23). No per-block-end
  copy exists. Its sha256 now is `4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7` (161 rows),
  unchanged since 235d633fa and equal to R-6's prefix and suffix in RUL §2b. The draft below cites that one value per
  block, as "cumulative index at R-6 end".
- **K05 cell tallies for R-2, R-3, R-5 and R-6.** room.log end lines do not give run/failed/not-run/not-started counts
  for these blocks, and the end-check files do not either. R-1 (room.log:3 and :10) and R-4 (room.log:341) are filled.
  The other four stay `____` for the lead's evidence or research's check.

```
## Record (2026-12-__): XC-02a/b/c, XC-03, XC-08 snapshot, XC-38

Sources: MidiGenesis-out (2b0788763) rc1-supp/endcheck-summary.txt (sha256
54529eef3bb367976fe022cc034e9fe6096869ad951f65be76abb0b13a246b23); rc1-supp/room.log (sha256 cb8abf0a…b2b2, read
11:58 EST); rp031/stage2/room.log end lines; rc1-supp/songs/index.csv (cumulative over R-1..R-6, sha256
4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7, tracked since 235d633fa; no per-block copy exists);
the A2 reconciliation adopted in rulings 2026-12-10 §20.2; agents-1210b/b28 (stage 1 wire sum). Reserved: the research
share holds 0.137250 and the ring 0.130600 (ring 0.147432 after R-3 P010) from before stage 1. These are the
pre-stage-1 holds of rulings §20.4 and §24, kept by the no-resend rule. They are the one ruled exception to "reserved 0"
in XC-02a, K07 and T4. Nothing else was reserved at any block end.

### XC-02a, stage 1 and stage 2 close (rulings §20.1, §20.4, §24)

Stage 1 | PASS | 02-ab 17:34:37 -> 04-c-P006 18:14:50 EST 12-09, 8 run folders, key-1 only | 01-connect rc 3 (keyfile.path_empty, 0 Claude requests) and P001 attempt 1 rc 2 (nothing sent), both 0 USD | spent 59.320934 -> 68.556782, delta 9.235848 = wire 9.235848 (228 dispatched, 228 results, 228 ok, 0 without result, 0 uncertain not resent) | ring 59.097536 -> 68.333384, gap 0.223398 unchanged | reserved: pre-stage-1 holds only (ring 0.130600 unchanged) | agents-1210b/b28 | research 2026-12-__ __:__ EST
Stage 2 | PASS | ended 2026-12-09 22:18:02 EST (var-a rc 0) | c2 rc 3 P001, P009, P021, P025: plan refused, 0 under ITT (1386e257b) | spent 68.556782 -> 130.396822, delta 61.840040 = wire 61.840040 (§20.2) | reserved: pre-stage-1 holds only (§20.4, §24) | checks read from room.log end lines as ruled in §20.1 | research 2026-12-__ __:__ EST

### XC-02b, fit log before R-1 (rulings §20.3)

Fit log | PASS (T2) | sent 2026-12-09 22:21 EST, cited in rc1-supp/room.log 22:21:17 | S0 130.396822 | R0 = min(370.00, 499.00 - S0) = 368.603178 | CAPS 499.00 | reserve 50.00 | ranks R-1..R-6, none cut (308.20 + 50 = 358.20 <= R0) | allocations as F4 | protocol 943095e2f, blob 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | research 2026-12-__ __:__ EST

### XC-02c, per-block checks R-1..R-6 (rulings §20.1, §20.2; §3b, §4, §2b)

R-1 R1-B2B4 | PASS | 15/15 checks (K01-K15) | spent 130.396822 -> 138.981198 delta 8.584376 = wire 8.584376 | reserved after: pre-stage-1 holds only | cells 89 run / 1 failed (P022 s2, rc 3 under K02, usage-limit 400 on key-1, not resent) / 0 not run (cap) / 0 not started of 90 (room.log:3 seg1 64 incl. P022 s2; room.log:10 seg2 26) | lock free 22:54:05 EST 12-09 (room.log:10, R-1 END CHECK CLEAN) | index.csv cumulative at R-6 end 4d979026…80d7 | key-1 -> key-2 once at P022 s2 (key-1 ring spent 135.753128, R1-B2B4.txt:64) | research 2026-12-__ __:__ EST
R-2 R2-A-low, R2-A-high-n6, R2-A-high | PASS | 17/17 checks (K01-K15, E1, E2) | spent 138.981198 -> 145.600990 delta 6.619792 = wire 6.619792 | reserved after: pre-stage-1 holds only | cells ____/____/____/____ of 30 + 30 | lock free 23:24:13 EST 12-09 (room.log:31; END CLEAN 23:24:26, :32) | index.csv cumulative 4d979026…80d7 | research 2026-12-__ __:__ EST
R-3 R3-C3-P001..P030 | PASS | 18/18 checks (K01-K15, S1, S2, S3); K07 under amended K07 (15394c207): ring reserved +0.016832 tied to P010's listed 503 | spent 145.600990 -> 162.468310 delta 16.867320 = wire 16.867320 | reserved after: pre-stage-1 holds plus the P010 0.016832 | cells ____/____/____/____ of 30 | lock free 00:24:44 EST 12-10 (room.log:136; END CLEAN 00:24:46, :137) | index.csv cumulative 4d979026…80d7 | research 2026-12-__ __:__ EST
R-4 R4-Clow, R4-Chigh P001..P030 | PASS | 21/21 checks (K01-K15, E1, E2, S1-S4); C-low 11 plan-refused briefs failed under ITT (rulings §4) | spent 162.468310 -> 190.821654 delta 28.353344 = wire 28.353344 | reserved after: as R-3 | cells C-low 30/30 and C-high 30/30 attempted (room.log:341); split ____/____/____/____ of 30 + 30 with the 11 C-low plan refusals counted as failed | lock free 04:15:10 EST 12-10 (room.log:340; END CLEAN 04:15:12, :341) | index.csv cumulative 4d979026…80d7 | research 2026-12-__ __:__ EST
R-5 R5-D2 + R5-D2-rank | PASS | 16/16 checks (K01-K15, D1; D1 audited 08:27:51-08:27:54 EST 12-10, rulings §3b) | spent 190.821654 -> 211.016974 delta 20.195320 = wire 20.195320 | reserved after: as R-3 | cells ____/____/____/____ of 300 | lock free 05:59:05 EST 12-10 after the paid line (room.log:347; D1 rank offline afterwards) | index.csv cumulative 4d979026…80d7 | open evidence item: D1 binary hash and exact command line from the lead (§20.9 (c), REG open 2); changes no check | research 2026-12-__ __:__ EST
R-6 R6-C4-P001..P015 | PASS | 18/18 checks (K01-K15, S1, S2, S3; rulings §2b) | spent 211.016974 -> 219.371478 delta 8.354504 = wire 8.354504 | reserved after: as R-3 | cells ____/____/____/____ of 15 | lock free 06:23:04 EST 12-10 (room.log:397; END CLEAN 06:23:07, re-hash 46/46, :398) | index.csv 4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7 | research 2026-12-__ __:__ EST

K14 for every block: R-1..R-6 all ended before the quiet window, which is on Sunday after the paid lane's last line
(BLK standing-GO amendment; rulings §37). No block line can fall inside it.

### XC-03, released room and "last evidence line has ended" (rulings §2b, §20.2, §24)

XC-03 | DONE | research's last evidence line, R-6 (R6-C4-P001..P015), ended 2026-12-10 06:23:03 EST | spend-total R6-C4-P015-spend-after.json (sha256 90f353ce…1361): research spent 219.371478, reserved 0.137250 (pre-stage-1 holds, §24) | CAPS 499.00 | room released under deviation item 37: 499.00 - 219.371478 - 0.137250 = 279.491272 USD (replaces 279.628522, §2b) | sentinel 499.00 written 08:22:19 EST (room.log:401) | research share unchanged at 219.371478 at 11:53:04 EST 12-10 (midi/M6a/after-lofi-1-s8.json) | RR (item 45), T1b (item 44), T2 (item 43) and lane O are exploratory, not evidence lines, and reopen no evidence line | research 2026-12-__ __:__ EST

### XC-08 snapshot, evidence spend (rulings §20.2; A2 sections 2-3)

<the XC-08 line of agents-1210b/b53 §2>

### XC-38, quiet-window list (rulings §5, §37)

XC-38 | DONE | K14, T1, T5 and section 7.0 step 6 now name the Sunday window with six runs: E06, E29, E41, E46, E49, then E15 attempt 4 | E04 runs in the normal queue (operator.log 08:54:41; rulings §19, §37); the 11:30:14 "same HOLD (E29 E04)" line awaits the lead's one-line placement note (B49 C2) | research 2026-12-__ __:__ EST
```

Still to fill before appending: dates and times on every line; the four K05 tallies marked `____` (R-2, R-3, R-5,
R-6, and R-4's split). XC-38's "DONE" also needs B21 §5's K14 replacement row and wording notes committed in the same
change, or the status should read "open (K14 text pending)".

---

## 4. C19: run note on deviation item 41's order wording

**Target:** a deviation entry (DEV, `docs/lab/paper/deviations.md` on main, and the matching
`docs/lab/paper/v2/deviation-log.md`). Deviation rows are the lead's (RUL §5), so research drafts this and the lead or
PM appends it. It needs no owner approval of its own: it records the owner's own "Move it after Sat (Recommended)"
(BLK standing-GO amendment) and the owner's 2026-12-09 ~20:45 EST CLAUDE.md amendment. It changes no question, unit,
measure, test, family or decision rule.

Item 41 (DEV line 254, origin/main 1c5fcbf2a) states two things the later decisions changed:

- its last sentence: "The paid lane runs in the order stage 2, R-1 to R-6 back to back, the quiet window, then MIDI
  M0-M5, leftover and reserve" (wording kept short here; full text in DEV);
- that Round 8 may merge "before Sat Dec 12 23:59 EST", which is no longer reachable once the window is on Sunday.

What happened (process records): the owner's "Move it after Sat (Recommended)" put the window after the paid lane's
last line (BLK amendment items 2-4). MIDI batches then ran between R-blocks (interleave R-1, M0, R-2, M1, ...: room.log
22:54:05 M0 gate and 22:54:48 M0 stop before any send) and keep running after R-6 (midi/ lanes T2, M6a at 11:53 EST
12-10). The quiet window now holds six runs (E06, E29, E41, E46, E49, then E15 attempt 4; RUL §37), and E04 runs in
the normal queue.

Append-ready entry (number: next free after the merged list; 47 if nothing else lands first):

```
47. **2026-12-10, run note on item 41's order (no change of design).** Item 41's last sentence gave the paid-lane order as stage 2, R-1 to R-6 back to back, the quiet window, then MIDI M0-M5, leftover and reserve. The order actually run follows the owner's later decision, verbatim via the PM session: "Move it after Sat (Recommended)" (research block checks, standing-GO amendment): the paid lane runs until Sat 2026-12-12 23:59 EST with MIDI batches interleaved between the R-blocks (R-1, M0, R-2, M1, R-3, M2, R-4, M3, R-5, M4, R-6, M5, then leftover and reserve; a MIDI batch starts only under the credit gate of that amendment); the MIDI lane and the exploratory lines (items 43-45, lane O) continue after R-6; and the quiet window opens on Sunday 2026-12-13, after the paid lane's last line has ended and "lock free" is logged, or at Sat 23:59 EST if later. The window holds six runs with nothing else on the machine: E06, E29, E41, E46, E49, then E15 attempt 4 (research rulings 2026-12-10 §5, §37); E04 runs in the normal queue. Because item 41's condition includes the quiet-window entries, "experiments done", and so the Round 8 merge into main, cannot come before the window ends; item 41's "this may be before Sat Dec 12 23:59 EST" no longer applies. Everything else in item 41 stands: the merge waits for the recorded entries and research's written verdict; MIDI lines run only on the frozen bin-root binaries (cddd8b152) or the labelled unfrozen reserve build; no Round 8 build or gate writes into the bin-root; no merge, gate or build runs inside the quiet window; reproduction uses only 3190b5597, the bin-root and the stored outputs. No evidence line ran in a different order: stage 2 and R-1 to R-6 ran in order, back to back apart from the interleaved MIDI batches, and ended 2026-12-10 06:23:07 EST. No question, unit, measure, threshold, test, family or decision rule changes.
```

If the lead prefers a shorter form, the minimum is: "Item 41's order is superseded by the owner's 'Move it after Sat
(Recommended)': MIDI is interleaved and continues; the quiet window (six runs, §37) is on Sunday after the paid lane's
last line; the Round 8 merge therefore follows the window. Nothing else in item 41 changes."

---

## 5. Figures not sourced

1. Key-4 and key-5 spend: key-4 is inferred as 0 from "rollovers 2" only; key-5 (lane O's separate v2 key ring) is not
   in any file read here. Key-3's 18.244492 is derived on that assumption.
2. Billed (wire) sums per key and per share for the MIDI, T2, T1b and O lanes: not summed (out of the evidence scope;
   needs the lanes' wire logs).
3. The 6.40 USD remainder of the share-vs-ring difference (§2 note b).
4. K05 cell tallies for R-2, R-3, R-5, R-6 and R-4's run/failed split.
5. Per-block-end index.csv hashes: none exist; one cumulative value is cited instead.
