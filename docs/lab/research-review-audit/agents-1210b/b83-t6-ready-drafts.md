# B83: paste-ready drafts for b80's ready steps B1, B2, B3 and B9 (2026-12-10, about 12:30 EST)

Doc-only research agent. Time from plain `date`: Thu Dec 10 12:28 EST 2026. Written on `research/paper` at 375d33afd.
Nothing was built, run, spent or committed, and no existing file was edited. The research lead applies these drafts.
No holdout path was opened, listed or searched. The work is outcome-blind. No result or result_outcome field, no
cells.jsonl `status`, no role-result token, no result or analysis output and no rulings §55 was read. MidiGenesis-out
(OUT, HEAD e8e876d1a, 12:27:18 EST) was used for process facts only:
- folder names under rp031/, rc1-supp/ and midi/, with any name containing "result" filtered out;
- `git diff` of the E32-r2 and E52-r2 sha files between 2b0788763 and e8e876d1a, which is empty, so they are unchanged.

Files the drafts edit, as read at 375d33afd:

| Short | File | sha256 |
|---|---|---|
| REG | docs/lab/research-review-audit/rc1-disclosure-register.md (last change 34f145ae9) | 12853290b5180d71586a633df0278ef41efe43d15eecea39740402253d64b321 |
| BLK | docs/lab/research-review-audit/rc1-supplement-block-checks.md (last change 8e6d52316; 432 lines) | 3665bc90e422326f0154ba226d40f86b50af53fd1bef6b41743fde1620acbf1d |
| X06 | docs/lab/research-review-audit/x06-research-closeout-checklist.md | 4809b9dbd1d858c848baf32f31c1777711076e6c0e13ad7e4d4a9fc309eb8225 |
| DEV | origin/main `docs/lab/paper/deviations.md` and `docs/lab/paper/v2/deviation-log.md` (origin/main b33d2d168; DEV last change 6e5f2c4da, items 1-49) | - |

Every "old" text below was checked with `grep -c -F`: each occurs exactly once in its file at 375d33afd.

---

## B1: REG item 23 update and close of open 4 (C8 / T6-2b)

**Done.** This is one commit touching REG only. The text is from b53 §1, with the facts re-checked against OUT
e8e876d1a: the sha files are unchanged since 2b0788763, and the four parts and both sha files are tracked.

### Edit 1 of 3: item 23, Status bullet

Old text (REG lines 809-811, occurs once):

```
    - **Status:** open. E32-r2's bundle needs a recorded sha256 and a stated storage place outside the repository, or
      an exclusion note. The same storage problem arose for E52-r2's bundle and the E03/E31 songs; those are closed
      (item 40).
```

New text:

```
    - **Update (research, 2026-12-10 {hh:mm} EST, agents-1210b/b53 §1, b83 B1):** storage route stated; item closed.
      The whole `rc1/offline/E32-r2/bundle.zip` (375,654,142 bytes, sha256
      4ff48fcd18fa7f848d90281015cbd48bdaed6e514da0eff852037b9e919e9eef, re-hashed by research 11:57 EST: equal) is
      excluded from MidiGenesis-out by `.git/info/exclude` because it is over GitHub's 100 MB file limit. Its
      byte-exact content is in git as 4 tracked parts (`bundle.zip.part-00` to `-03`, 94,371,840 x 3 + 92,538,622 =
      375,654,142 bytes), each with its sha256 in the tracked `bundle.zip.parts.sha256`; the tracked
      `bundle.zip.sha256` records the whole file's sha256, size and mtime (01:07:45 EST) and the exclusion. Rejoin:
      `cat bundle.zip.part-* > bundle.zip` in name order, then compare the whole sha256. The whole file is also kept on
      disk at its run path and in the lead's backup folder C:/GIT/MidiGenesis-evidence-large/rc1/offline/E32-r2/.
      Tracked at MidiGenesis-out 2b0788763 (sha files since 5d4fef48b; unchanged at e8e876d1a). E52-r2's bundle uses
      the same route (147,566,147 bytes, sha256 473bea03…e434, 2 parts), as do E03-r2 and E08-r2 (item 40). E32 stays
      recorded not_run (analysis_error); its record does not rest on the bundle. The MG-1031 sweep scans the whole zip
      (or the rejoined parts) inside the archive (§19).
    - **Status:** closed. Earlier (before this update): open; E32-r2's bundle needed a recorded sha256 and a stated
      storage place outside the repository, or an exclusion note. The same storage problem arose for E52-r2's bundle
      and the E03/E31 songs; those are closed (item 40).
```

### Edit 2 of 3: open 4 in "Still open after this addendum"

Old text (REG line 1482, occurs once):

```
4. E32-r2 bundle.zip sha256 and storage place outside the repository, or an exclusion note (item 23).
```

New text:

```
4. ~~E32-r2 bundle.zip sha256 and storage place outside the repository, or an exclusion note (item 23).~~ Closed
   2026-12-10 (item 23 update, agents-1210b/b53 §1): sha256 in the tracked index, whole file excluded, content
   tracked as 4 hashed parts, on-disk copies named.
```

### Edit 3 of 3: count line

Old text (REG line 1509, occurs once; the line continues with "§50)." on line 1510, which stays as it is):

```
57 also concern RC1 entries and are filed in Part B in sequence). Open: 10 (6 carried from b8, 4 new: 7, 9, 10, 11; open 8 closed by
```

New text:

```
57 also concern RC1 entries and are filed in Part B in sequence). Open: 9 (5 carried from b8, 4 new: 7, 9, 10, 11; open 4 closed by the item 23 update, open 8 closed by
```

The result reads "... open 4 closed by the item 23 update, open 8 closed by §50)." Nothing else in REG changes. The
heading "Still open after this addendum (2026-12-10, about 12:05 EST)" is left as it is. If research wants the time to
match, a fourth edit can replace `about 12:05 EST)` in that heading (it occurs once) with the time of the commit.

Commit subject (suggested): `REG: item 23 storage route stated, open 4 closed (b53 §1, b83 B1)`.

---

## B2: BLK "## Record" section (C12 + C11 + XC-38)

**Done.** The target is BLK, `docs/lab/research-review-audit/rc1-supplement-block-checks.md`.

**Insertion point:** append at the end of the file, after the last line (line 432,
`   into the RC1 disclosure register addendum. If every key refuses, the lane stops.`). Leave one blank line before
`## Record`. The new section follows "### Standing rule: automatic key switching".

Make every edit below in **one commit**: the Record section, the BLK wording edits (B2-b) and the X06 row edits
(B2-c). XC-38 may read DONE only if the K14 row is in that same commit. Before committing, replace the placeholders
everywhere:
- `{DATE}`: the commit date (2026-12-10);
- `{SIGN}`: research's sign-off, as `2026-12-10 hh:mm`.

The acceptance check is that no `____`, `__:__`, `{DATE}` or `{SIGN}` is left.

### B2-a: the section (append-ready)

Changes from b62 §2:
- (a) The R-3 line is changed as ruled in §65.
- (b) The XC-08 line is b53 §2's line, corrected as ruled in §62. Each share is taken from the build that knows it. The
  share-ring gap is split into its known parts, and the 6.40 remainder is stated as unreconciled, never 0.
- (c) B21 §5's K14 replacement row and the "Earlier" wording are added under XC-38.

Everything else is b62 §2 as written. Its values were checked in b62 §3.

```
## Record ({DATE}): XC-02a/b/c, XC-03, XC-08 snapshot, XC-38

Sources: MidiGenesis-out (2b0788763) rc1-supp/endcheck-summary.txt (sha256
54529eef3bb367976fe022cc034e9fe6096869ad951f65be76abb0b13a246b23); rc1-supp/room.log (sha256
cb8abf0ab61569faf400049f1bab846a3aff354d44acf0c80261303a50a932b2, 401 lines); rp031/stage2/room.log end lines (sha256
b219b4337a1fd759b8d910c0156bd5999bd17c64128674918b6b9606bbbf1721); rc1-supp/songs/index.csv (cumulative over R-1..R-6,
sha256 4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7, tracked since 235d633fa; no per-block copy
exists); K05 cell tallies from room.log start/end rc and plan.status tokens (aisong) and from cells.jsonl row counts,
distinct prompt-seed ids and usage_complete with the line rc and "fails" count (bench), never from cells.jsonl status;
the A2 reconciliation adopted in rulings 2026-12-10 §20.2; agents-1210b/b28 (stage 1 wire sum); agents-1210b/b62
(tallies and line checks; R-3 as ruled in §65). Reserved: the research share holds 0.137250 and the ring 0.130600 (ring
0.147432 after R-3 P010) from before stage 1. These are the pre-stage-1 holds of rulings §20.4 and §24, kept by the
no-resend rule. They are the one ruled exception to "reserved 0" in XC-02a, K07 and T4. Nothing else was reserved at
any block end.

### XC-02a, stage 1 and stage 2 close (rulings §20.1, §20.4, §24)

Stage 1 | PASS | 02-ab 17:34:37 -> 04-c-P006 18:14:50 EST 12-09, 8 run folders, key-1 only | 01-connect rc 3 (keyfile.path_empty, 0 Claude requests) and P001 attempt 1 rc 2 (nothing sent), both 0 USD | spent 59.320934 -> 68.556782, delta 9.235848 = wire 9.235848 (228 dispatched, 228 results, 228 ok, 0 without result, 0 uncertain not resent) | ring 59.097536 -> 68.333384, gap 0.223398 unchanged | reserved: pre-stage-1 holds only (ring 0.130600 unchanged) | agents-1210b/b28 | research {SIGN} EST
Stage 2 | PASS | ended 2026-12-09 22:18:02 EST (var-a rc 0, rp031/stage2/room.log:254) | c2 rc 3 P001, P009, P021, P025: plan refused, 0 under ITT (1386e257b) | spent 68.556782 -> 130.396822, delta 61.840040 = wire 61.840040 (§20.2) | reserved: pre-stage-1 holds only (§20.4, §24) | checks read from room.log end lines as ruled in §20.1 | research {SIGN} EST

### XC-02b, fit log before R-1 (rulings §20.3)

Fit log | PASS (T2) | sent 2026-12-09 22:21 EST, cited in rc1-supp/room.log 22:21:17 (room.log:1) | S0 130.396822 | R0 = min(370.00, 499.00 - S0) = 368.603178 | CAPS 499.00 | reserve 50.00 | ranks R-1..R-6, none cut (308.20 + 50 = 358.20 <= R0) | allocations as F4 | protocol 943095e2f, blob 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | research {SIGN} EST

### XC-02c, per-block checks R-1..R-6 (rulings §20.1, §20.2; §3b, §4, §2b; §65)

R-1 R1-B2B4 | PASS | 15/15 checks (K01-K15) | spent 130.396822 -> 138.981198 delta 8.584376 = wire 8.584376 | reserved after: pre-stage-1 holds only | cells 89 run / 1 failed (P022 s2, rc 3 under K02, usage-limit 400 on key-1, not resent) / 0 not run (cap) / 0 not started of 90 (room.log:3 seg1 64 incl. P022 s2; room.log:10 seg2 26; cells.jsonl 90 rows, 90 distinct prompt-seed cells, 1 with usage_complete false) | lock free 22:54:05 EST 12-09 (room.log:10, R-1 END CHECK CLEAN) | index.csv cumulative at R-6 end 4d979026…80d7 | key-1 -> key-2 once at P022 s2 (key-1 ring spent 135.753128, R1-B2B4.txt:64) | research {SIGN} EST
R-2 R2-A-low, R2-A-high-n6, R2-A-high | PASS | 17/17 checks (K01-K15, E1, E2) | spent 138.981198 -> 145.600990 delta 6.619792 = wire 6.619792 | reserved after: pre-stage-1 holds only | cells A-low 30 run / 0 failed / 0 not run (cap) / 0 not started of 30 (room.log:20 rc=0, :21 fails 0; cells.jsonl 30 rows, 30 distinct, usage_complete 30/30); A-high 30 / 0 / 0 / 0 of 30, n = 30 by E2 (room.log:26), of which 6 cells from the A-high-n6 line (room.log:24 rc=0, :25 fails 0; cells.jsonl 6 rows) replayed at 0 USD on the second line (room.log:29 rc=0, :30 fails 0; cells.jsonl 30 rows, 30 distinct, usage_complete 30/30; checkpoint 53 answers - wire 44 fresh dispatches = 9 replayed requests = n6's 9 dispatches) | lock free 23:24:13 EST 12-09 (room.log:31; END CLEAN 23:24:26, :32) | index.csv cumulative 4d979026…80d7 | research {SIGN} EST
R-3 R3-C3-P001..P030 | PASS | 18/18 checks (K01-K15, S1, S2, S3); K07 under amended K07 (15394c207): ring reserved +0.016832 tied to P010's listed 503 | spent 145.600990 -> 162.468310 delta 16.867320 = wire 16.867320 | reserved after: pre-stage-1 holds plus the P010 0.016832 | cells 28 rc 0 / 1 failed P017 (K02: rc=3 plan.status=refused, room.log:89, failed under ITT) / 1 route failure P010 (HTTP 503 on call 10, rc 3 with plan.status=proposed, room.log:63, :66, fails 1; not resent, :65-66; not a K02 refusal, so not counted failed under K05; the plan realised offline in the main analysis and a route failure in the route-completion rate, rulings §20.6) / 0 not run (cap) / 0 not started, 30 of 30 (room.log:35-135: 30 distinct start lines, 30 distinct end lines; rulings §65) | lock free 00:24:44 EST 12-10 (room.log:136; END CLEAN 00:24:46, :137) | index.csv cumulative 4d979026…80d7 | research {SIGN} EST
R-4 R4-Clow, R4-Chigh P001..P030 | PASS | 21/21 checks (K01-K15, E1, E2, S1-S4); C-low 11 plan-refused briefs failed under ITT (rulings §4) | spent 162.468310 -> 190.821654 delta 28.353344 = wire 28.353344 | reserved after: as R-3 | cells C-low 30/30 and C-high 30/30 attempted (room.log:341); C-low 19 run / 11 failed / 0 not run (cap) / 0 not started of 30 (room.log:148-339: 30 distinct starts and ends; 19 rc=0; rc=3 plan.status=refused for P002 :158, P004 :171, P007 :189, P011 :214, P012 :224, P013 :228, P015 :241, P019 :266, P022 :288, P023 :292, P024 :302, the list of rulings line 39); C-high 30 run / 0 / 0 / 0 of 30 (room.log:151-336: 30 distinct starts and ends, all rc=0) | lock free 04:15:10 EST 12-10 (room.log:340; END CLEAN 04:15:12, :341) | index.csv cumulative 4d979026…80d7 | research {SIGN} EST
R-5 R5-D2 + R5-D2-rank | PASS | 16/16 checks (K01-K15, D1; D1 audited 08:27:51-08:27:54 EST 12-10, rulings §3b) | spent 190.821654 -> 211.016974 delta 20.195320 = wire 20.195320 | reserved after: as R-3 | cells 300 run / 0 failed / 0 not run (cap) / 0 not started of 300 (room.log:344 start 04:15:15, :345 end rc=0 05:59:04, :346 fails 0; cells.jsonl 300 rows, 300 distinct prompt-seed cells, usage_complete 300/300; wire 300 dispatch / 300 result) | lock free 05:59:05 EST 12-10 after the paid line (room.log:347; D1 rank offline afterwards) | index.csv cumulative 4d979026…80d7 | open evidence item: D1 binary hash and exact command line from the lead (§20.9 (c), REG open 2); changes no check | research {SIGN} EST
R-6 R6-C4-P001..P015 | PASS | 18/18 checks (K01-K15, S1, S2, S3; rulings §2b) | spent 211.016974 -> 219.371478 delta 8.354504 = wire 8.354504 | reserved after: as R-3 | cells 14 run / 1 failed (P001 rc=3 plan.status=refused, room.log:353, failed under ITT) / 0 not run (cap) / 0 not started of 15 (room.log:352-396: 15 distinct starts and ends, 14 rc=0; last end P015 rc=0 06:23:03, :396) | lock free 06:23:04 EST 12-10 (room.log:397; END CLEAN 06:23:07, re-hash 46/46, :398) | index.csv 4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7 | research {SIGN} EST

K14 for every block: R-1..R-6 all ended before the quiet window, which is on Sunday after the paid lane's last line
(BLK standing-GO amendment; rulings §37). No block line can fall inside it. K14's wording is replaced below (XC-38).

### XC-03, released room and "last evidence line has ended" (rulings §2b, §20.2, §24)

XC-03 | DONE | research's last evidence line, R-6 (R6-C4-P001..P015), ended 2026-12-10 06:23:03 EST (room.log:396) | spend-total R6-C4-P015-spend-after.json (sha256 90f353ce…1361): research spent 219.371478, reserved 0.137250 (pre-stage-1 holds, §24) | CAPS 499.00 | room released under deviation item 37: 499.00 - 219.371478 - 0.137250 = 279.491272 USD (replaces 279.628522, §2b) | sentinel 499.00 written 08:22:19 EST (room.log:401) | research share unchanged at 219.371478 at 11:53:04 EST 12-10 (midi/M6a/after-lofi-1-s8.json) | RR (item 45), T1b (item 44), T2 (item 43) and lane O are exploratory, not evidence lines, and reopen no evidence line | research {SIGN} EST

### XC-08 snapshot, evidence spend (rulings §20.2, §62; A2 sections 2-3)

XC-08 snapshot | evidence half at R-6 end, 2026-12-10 06:23:03 EST (R6-C4-P015-spend-after.json, sha256 90f353ce…1361): research spent 219.371478, reserved 0.137250 (pre-stage-1 holds, §24) | wire-log charged_usd per evidence line: RP-031 stage 1 9.235848 (spent 59.320934 -> 68.556782, delta = wire, 228/228/228, 0 without result, 0 uncertain not resent; agents-1210b/b28) | stage 2 61.840040 | R-1 8.584376 | R-2 6.619792 | R-3 16.867320 | R-4 28.353344 | R-5 20.195320 | R-6 8.354504 (A2, §20.2) | R-1..R-6 88.974656 against 308.20 + 50 | stage 1 + stage 2 + R-1..R-6 = 160.050544 = 219.371478 - 59.320934 | delta minus wire 0.000000 on every block and run folder | equal to spend-total: yes | now, each share from the build that knows it (§62): research and engineering from the frozen 3190b5597 spend-total at 2026-12-10 11:53:04 EST (MidiGenesis-out 2b0788763, midi/M6a/after-lofi-1-s8.json sha256 3db77aa87f623f9482b72e5dc4c19f9b287e2b9abb954e4482a99f026cea2e3e): research unchanged at 219.371478 / 0.137250, engineering 116.212772; reserve from the reserve-build view, 23.534042 at T2's END (midi/T2/after-24-a2.json 11:49:51, sha256 71e4eeb058346a3acbf608bdf0ce5ca70d6ca8a6326490f6b6db9d80d17ec95c; the frozen view prints no reserve spent figure); ring (either build) spent 346.397344 reserved 0.147432, active key-3, rollovers 2 (key-1 135.753128 at R-1 P022 s2; key-2 192.399724, capped 192.42 at 10:55) | shares minus ring (reserve-build view at T2's END) 12.573516: pre-stage-1 gap 0.223398 (b28); evidence-lane growth 1.752356 (§20.5); 4.204130 T2 zero-token key-2 credit refusals (rows 3-24, 10:47:00-10:47:45, booked in the reserve share at worst case, not billed on the ring; §31 (c), §62); about 6.40 (6.393632 by subtraction) unreconciled, under review: the lead lists it per send in the reconciliation (§62); outside the evidence lines, so the evidence half is unaffected | MIDI lane (engineering and reserve shares; released research room after 08:22:19 EST, labelled not evidence), RR, T1b, T2 and O kept apart | research {SIGN} EST

### XC-38, quiet-window list (rulings §5, §37)

XC-38 | DONE | K14 (row below), T1, T5 and section 7.0 step 6 now name the Sunday window with six runs: E06, E29, E41, E46, E49, then E15 attempt 4; changed in this commit | E04 runs in the normal queue (operator.log 08:54:41; rulings §19, §37); the 11:30:14 "same HOLD (E29 E04)" line awaits the lead's one-line placement note (B49 C2) | research {SIGN} EST

K14 replacement row (replaces the §3.1 K14 row for every check from {DATE}; the §3.1 row stays as the earlier text):

| K14 | Quiet windows | No line of the block, and no dispatch, falls inside the logged quiet window. The window is on Sunday 2026-12-13. It opens after the paid lane's last line has ended (or Sat 2026-12-12 23:59 EST, whichever is later), "lock free" is logged and research's "research quiet" is sent. It holds six runs with nothing else on the machine: the five quiet entries E06, E29, E41, E46 and E49 (E29 confirmed back in by the PM 2026-12-09 after deviation item 42), then E15 attempt 4 (rulings 2026-12-10 §5, §37). A run that fails is recorded not_run with its cause and is not rerun in the window (§37). ~~Earlier (before 2026-12-10): The five quiet entries ran in a hand-over gap with no paid line in flight, after research's "research quiet".~~ |

Earlier wording, kept here because this commit changes it in place (rulings §37):
- 7.0 step 6, earlier (before {DATE}): "The quiet window runs: E06, E29, E41, E46 and E49, with no paid line in flight.
  The lead reports "window closed". Research sends T5."
- T1, earlier (before {DATE}): "The window is for the five quiet entries only: E06, E29, E41, E46 and E49, in matrix
  order, each in its own fresh process and output folder."
- T5, earlier (before {DATE}): "MIDI M0 may start now." and "{all five quiet entries ran in the window | window broken
  at <hh:mm> by <cause>; disclosed, not rerun}".
```

### B2-b: BLK in-place edits, in the same commit

Every old text below occurs once in BLK.

1. §3.1 K14 row (line 91). Old text: `after research's "research quiet". |`. New text:
   `after research's "research quiet". Replaced {DATE}: see "## Record", XC-38 (K14 replacement row; six runs on Sunday). |`
   This keeps the earlier text and points to the row. If research would rather replace the row in place, use the
   whole b21 §5 row as the new line 91 and drop the copy in the Record.
2. 7.0 step 6. Old text:
   `6. The quiet window runs: E06, E29, E41, E46 and E49, with no paid line in flight. The lead reports "window closed".`
   New text:
   `6. The quiet window runs on Sunday: E06, E29, E41, E46 and E49, then E15 attempt 4, with nothing else on the machine. The lead reports "window closed".`
   Rewrap to about 120 columns if wanted. The next line, `   Research sends T5.`, is unchanged.
3. T1. Old text:
   `> The window is for the five quiet entries only: E06, E29, E41, E46 and E49, in matrix order, each in its own fresh`
   New text:
   `> The window is for the five quiet entries E06, E29, E41, E46 and E49, in matrix order, then E15 attempt 4, each in its own fresh`
4. T5, first edit. Old text: `> MIDI M0 may start now.`. New text: `> The MIDI lane continues.`
5. T5, second edit. Old text: `{all five quiet entries ran in the window | window broken at <hh:mm>`. New text:
   `{all six quiet-window runs ran | window broken at <hh:mm>`

### B2-c: X06 row edits, in the same commit

Every old text below occurs once in X06.

1. XC-01 (line 115). Old text:
   `Send "research quiet" before the quiet window for E06, E29, E41, E46 and E49.`
   New text:
   `Send "research quiet" before the quiet window for E06, E29, E41, E46 and E49, then E15 attempt 4 (Sunday 2026-12-13; rulings §37).`
2. XC-38 (line 189), first edit. Old text:
   `| XC-38 | Quiet window entries are now E06, E29, E41, E46 and E49. |`
   New text:
   `| XC-38 | Quiet window runs are E06, E29, E41, E46 and E49, then E15 attempt 4, on Sunday (six runs; rulings §37). Earlier list: E06, E29, E41, E46 and E49 (before that E41, E46 and E49). |`
3. XC-38, second edit. Old text:
   `partial (this file and BLK sections 1 and 7 use the five; BLK K14 still reads "E46, E41 or E49", to fix in BLK)`
   New text:
   `done (K14, T1, T5 and 7.0 step 6 fixed in the BLK "## Record" commit of {DATE}; earlier state: partial)`
4. Optional, keeps the counts true. Old text: `XC-38 is partial.` New text: `XC-38 is done ({DATE}).`
   The "15 partial" figure in X06 line 201 is a 2026-12-09 count. Leave it as it is, or recount it in the same
   commit.

Notes for research:
- XC-38's acceptance column ("XC-01, XC-23 and BLK use this list of five") still says five. XC-23 is a "may follow"
  row, so it can be updated when it is filled.
- B21 §5 says that "A1 and S1 still say 7 runs". In b13 (A1 table and S1) no "7 runs" was found at 375d33afd, and b13
  W3 already lists six. Nothing to change there.
- The XC-08 "now" values are as at 11:53. If research appends later, the evidence half is unchanged. Refresh the
  "now" values only from a newer frozen spend-total and a newer reserve-build spend-total. Keep the §62 split.
- Process facts only in this section: no cells.jsonl `status` and no role-result token is cited.

Commit subject (suggested): `BLK: Record section (XC-02a/b/c, XC-03, XC-08 snapshot, XC-38 with K14), X06 XC-01/XC-38 (b62, b83 B2)`.

---

## B3: deviation item 50, run note on item 41's order (C19)

**Done (draft for the lead).** DEV items 47, 48 and 49 are on origin/main (49 at 6e5f2c4da, 12:15:43 EST; origin/main
b33d2d168 at 12:24:53 EST), so the number is **50**. Deviation rows belong to the lead (RUL §5), so research sends
this through the PM. The note records two decisions the owner has already made:
- the owner's "Move it after Sat (Recommended)" (BLK standing-GO amendment);
- the owner's 2026-12-09 ~20:45 EST CLAUDE.md amendment.

It changes no question, unit, measure, threshold, test, family or decision rule. The lead appends it with the owner's
words for the append itself, in the same form as items 46-49.

The text is from b53 §4, with the following corrections:
- it is renumbered 47 -> 50;
- item 41's sentence is quoted with its capital "This";
- the end of R-6 is given as the last line's end (06:23:03), with END CLEAN at 06:23:07;
- the lanes after R-6 now name M6a/M6b.

**`docs/lab/paper/deviations.md`.** Append after item 49 with one blank line between them, in the same form as
items 47-49:

```
50. **2026-12-10, run note on item 41's order (no change of design).** Item 41's last sentence gave the paid-lane order as stage 2, R-1 to R-6 back to back, the quiet window, then MIDI M0-M5, leftover and reserve. The order actually run follows the owner's later decision, verbatim via the PM session: "Move it after Sat (Recommended)" (research block checks, standing-GO amendment): the paid lane runs until Sat 2026-12-12 23:59 EST with MIDI batches interleaved between the R-blocks (R-1, M0, R-2, M1, R-3, M2, R-4, M3, R-5, M4, R-6, M5, then leftover and reserve; a MIDI batch starts only under the credit gate of that amendment); the MIDI lane (including M6a and M6b) and the exploratory lines (items 43-45, 47, 48) continue after R-6; and the quiet window opens on Sunday 2026-12-13, after the paid lane's last line has ended and "lock free" is logged, or at Sat 23:59 EST if later. The window holds six runs with nothing else on the machine: E06, E29, E41, E46, E49, then E15 attempt 4 (research rulings 2026-12-10 §5, §37); a run that fails there is recorded not_run with its cause and is not rerun; E04 runs in the normal queue. Because item 41's condition includes the quiet-window entries, "experiments done", and so the Round 8 merge into main, cannot come before the window ends; item 41's "This may be before Sat Dec 12 23:59 EST" no longer applies. Everything else in item 41 stands: the merge waits for the recorded entries and research's written verdict; MIDI lines run only on the frozen bin-root binaries (cddd8b152) or the labelled unfrozen reserve build; no Round 8 build or gate writes into the bin-root; no merge, gate or build runs inside the quiet window; reproduction uses only 3190b5597, the bin-root and the stored outputs. No evidence line ran in a different order: stage 2 and R-1 to R-6 ran in order, back to back apart from the interleaved MIDI batches; R-6's last line ended 2026-12-10 06:23:03 EST (end check clean 06:23:07). No question, unit, measure, threshold, test, family or decision rule changes. Owner: '{owner's words}', in answer to 'May I append deviation item 50, a run note that item 41's paid-lane order is superseded by your "Move it after Sat (Recommended)"?' ({hh:mm} EST, lead session); the order itself: "Move it after Sat (Recommended)" (PM session, 2026-12-09) and the CLAUDE.md amendment of 2026-12-09 ~20:45 EST ("round8 can merge into main after the experiments are done, while the midi run is happening").
```

**`docs/lab/paper/v2/deviation-log.md`.** Append after the item 49 entry (the file's last entry, line 192) with one
blank line between them. Use the blockquote form the file uses for item 49. The text is byte-equal to the item above
from `**2026-12-10, run note` onward:

```
> **2026-12-10, run note on item 41's order (no change of design).** Item 41's last sentence ... (identical text through the owner line).
```

Lead's check after the append:
- On main, the item 50 body is the same in both files. Compare with
  `diff <(git show main:docs/lab/paper/deviations.md | grep '^50\. ' | sed 's/^50\. //') <(git show main:docs/lab/paper/v2/deviation-log.md | grep '^> \*\*2026-12-10, run note' | sed 's/^> //')`;
  it must print nothing.
- No other item changes.

If the lead prefers the short form, b53 §4 gives the minimum: "Item 41's order is superseded by the owner's 'Move it
after Sat (Recommended)': MIDI is interleaved and continues; the quiet window (six runs, §37) is on Sunday after the
paid lane's last line; the Round 8 merge therefore follows the window. Nothing else in item 41 changes." It gets the
same number, 50, and the same owner line.

Message to the lead via PM (paste-ready):

> From research to the lead, via PM. Deviation item 50 (run note on item 41's order; C19 of b49) is ready at
> research/paper {sha}, docs/lab/research-review-audit/agents-1210b/b83-t6-ready-drafts.md §B3. It records the owner's
> "Move it after Sat (Recommended)" and the 2026-12-09 ~20:45 EST CLAUDE.md amendment. It changes no question, unit,
> measure, test, family or rule. Please append it as item 50 to deviations.md and v2/deviation-log.md on main, with the
> owner's words for the append. The two bodies must be byte-equal. Research checks both at XC-04 (D6).

---

## B9: §70 per-line truncated-role table, template (counts blank)

**Done (template).** This is a new file or a section of the T6 report draft. The rows are filled at step E1 from the
T6-released run records, and only then. Rulings §70.3: no result is reclassified. Each line reports its count as a
process field beside its result, with the fixed wording "includes offline fallback parts where roles were truncated".
REG items 10 (39 truncated answers in RC1) and 56 are the cross-checks. MG-1141 is not needed for RC1; it is needed
before the 400 USD study.

Column definitions (b81 §1.2, §2.7):

- **Upper bound (U).** The number of distinct `id` values among `event == "result"` lines in the final folder's
  `wire.jsonl` where `stop_reason` is `"max_tokens"` or `"length"`, or `failure_code` is `"response.truncated"`.
  Production runs use `wire-claude.jsonl` and `wire-qwen.jsonl`. These are truncated sends. Not every one ended in a
  fallback, so U is an upper bound on roles that fell back.
  - Never read `result.json` `wire.results[]` for a resumed run: it holds the last process only.
  - Never add a `-segN-copy` or `-seg1-copy` folder's wire log. A resumed run appends to the final folder's
    wire.jsonl (§62 addendum).
- **Lower bound (L), aisong lines only.** The number of `result.json` `generation.tool_loop_failures` entries ending in
  `: response.truncated` or `: tool.truncated`. These name the role. `tool.truncated` also covers context-window
  cases and cannot be split. For bench and fullsong lines L is "n/a (no role path)". Whether a fallback exists there
  at all is a lead fact.
- **Reader file.** The file or files U and L are read from, relative to C:/GIT/MidiGenesis-out. The lead confirms each
  path and each writer before T6 (b81 §2.7). b80 B9 also names the lead's process logs as a source.
- Not used before T6: the "S2 truncated/failed role results" token on aisong end lines in room.log and the run logs
  (§65 excludes it from briefs until T6). After T6 it may serve as a third cross-check, labelled as such.

| Line | Writer (lead confirms) | Songs / cells (process count) | U: truncated sends (final-folder wire log) | L: roles named in tool_loop_failures (aisong) | Reader file(s) | REG item 10 cross-check | Wording beside the result | Source confirmed by lead (time) |
|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | 02-ab, 03-d bench; 04-c-P001..P006 aisong | | | | rp031/stage1/{02-ab,03-d,04-c-P00n}/wire.jsonl; 04-c-P00n result.json (L). P001 attempt 1 (rc 2) sent nothing | | includes offline fallback parts where roles were truncated | |
| RP-031 stage 2 | b2..b5-ab, b2..b5-d bench; c-P0nn (C), c2/var-* (C2) aisong | | | | rp031/stage2/<run folder>/wire.jsonl; aisong result.json (L). The ruling fcb838c67 column read result.json, which is exact for single-process cells only | REG open 1: the 6 stage-2 truncated answers | same | |
| R-1 | bench (R1-B2B4) | 90 cells | | n/a | rc1-supp/R1-B2B4/wire.jsonl (final folder; never R1-B2B4-seg1-copy) | | same | |
| R-2 A-low | bench | 30 | | n/a | rc1-supp/R2-A-low/wire.jsonl | | same | |
| R-2 A-high | bench | 30 (6 replayed from n6) | | n/a | rc1-supp/R2-A-high/wire.jsonl plus rc1-supp/R2-A-high-n6/wire.jsonl. Replayed answers write no new result event, so the 6 replayed cells' sends sit in n6's log. Count each id once | | same | |
| R-3 | aisong | 30 | | | rc1-supp/R3-C3-P0nn/wire.jsonl and result.json, P001..P030 | | same | |
| R-4 C-low | aisong | 30 | | | rc1-supp/R4-Clow-P0nn/wire.jsonl and result.json | | same | |
| R-4 C-high | aisong | 30 | | | rc1-supp/R4-Chigh-P0nn/wire.jsonl and result.json | | same | |
| R-5 | bench (R5-D2; the R5-D2-rank step is offline) | 300 | | n/a | rc1-supp/R5-D2/wire.jsonl | | same | |
| R-6 | aisong | 15 | | | rc1-supp/R6-C4-P0nn/wire.jsonl and result.json, P001..P015 | | same | |
| MIDI M0 | per M0-run.log | | | | midi/M0/<song folder>/wire.jsonl; result.json if aisong | n/a (not RC1) | same | |
| MIDI M1, M1c-1..M1c-10 | per run log | | | | midi/M1/…, midi/M1c-n/… (one row each when filled) | n/a | same | |
| MIDI M2, M3, M4, M5a | per run log | | | | midi/M2/…, midi/M3/…, midi/M4/…, midi/M5a/… (one row each) | n/a | same | |
| MIDI M6a, M6b | per run log | | | | midi/M6a/…, midi/M6b/… (one row each) | n/a | same | |
| T1 | per T1-run.log | | | | midi/T1-s2, midi/T1-s3 final folders. The lead names which of `-done`, `-seg1` and the base folder is final; never a segment copy | n/a | same | |
| T1b (L1..L6) | bench claude-tools (item 44) | | | n/a | midi/T1b-L1..L6 final folders, as for T1 | n/a | same | |
| T2 | aisong (item 43; reserve build 8555d5e46) | 24 rows run, of 96 (§56) | | | midi/T2/<row folder>/wire.jsonl and result.json. An `-a2` attempt is its own folder: zero-token refusals send no result event | n/a | same | |
| RR-1a | bench claude-direct-mgl + claude-tools, seed 31 (item 47) | | | n/a | rc1-supp/RR/<RR-1a final folder>/wire.jsonl; never `-segN-copy` (§62) | n/a | same | |
| RR-1b | as RR-1a, seed 32 | | | n/a | rc1-supp/RR/<RR-1b final folder>/wire.jsonl | n/a | same | |
| O | aisong (item 48) | 40 pairs, O arm | | | optimised-stream O folders (the lead names them; per-song result files only, L47). `-a2` folders are separate attempts | n/a | same | |
| O-min | aisong, `--role-tools off` (one turn per role, no tool loop) | 40 pairs, O-min arm | | L likely 0 by design (no tool loop); the lead confirms | as O | n/a | same | |

Rows for RR-2..RR-5 and MG-642 `production`, if they run, follow the same columns (b81 §2.7). RR-3 and RR-5 are
aisong, so U and L both apply; read only the final folder. Fill rule: every row gets a count, or "unknown, source
missing" with the missing file named (b80 E1 acceptance).
