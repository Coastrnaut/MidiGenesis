# B49: T6 status snapshot (2026-12-10, 11:49 EST)

Doc-only research agent. Time from plain `date`: Thu Dec 10 11:49:25 EST 2026. Nothing was built, run, spent,
committed or edited except this file. No holdout path was opened, listed or searched; every listing was filtered with
`grep -iv holdout`.

Sources:
- OPLOG = `C:/GIT/MidiGenesis-out/rc1/offline/operator.log` (file time 11:44); BINLOG = `operator-binary.log` (20 lines,
  last 11:44:01).
- `Exx[-rN].txt` summary files in the same folder. Only process fields were used: `status`, `outcome`, `runner_exit`,
  `reason` (failures only), `manifest_sha256`, `selfcheck`.
- MidiGenesis-out git: HEAD = origin/main = b641bbc85 (11:40:21 EST, "holdout paths 0"); `git ls-files` and
  `git status` for rc1/offline, rc1-supp and rp031; `.git/info/exclude`.
- Research files on research/paper at 907e7d23f: B13 = `agents-1210b/b13-t6-readiness-tracker.md` (about 11:30); B21 =
  `agents-1210b/b21-t6-paperwork.md`; A4 = `agents-1210/a4-offline-and-closeout-tracker.md` (entry list and MG ids);
  RUL = `rulings-2026-12-10.md` (§5, §19, §20, §24, §37, §38, §42, §49); REG = `rc1-disclosure-register.md`
  (addendum a6729d355); BLK = `rc1-supplement-block-checks.md`.
- DEV = main `docs/lab/paper/deviations.md` at 1c5fcbf2a (11:02 EST). Its items run to 46.

**Outcome-blindness note (disclosed).** The summary JSON files and the OPLOG entry lines also hold a `result_outcome` /
`result` field next to the process fields. One grep of the summary files and one cut of the OPLOG lines showed that
field for the entries that ran: E02, E03, E08, E17, E31 and E42. This file does not reproduce those values, and
nothing below depends on them. A later brief should drop `result_outcome` from its field list and cut OPLOG lines
before the `result` field.

## 1. Counts

| State (as of 11:49 EST) | n | Entries |
|---|---|---|
| Ran, outcome complete (process field; research's XC-09 check not done yet) | 6 | E08, E03, E31, E17, E42, E02 |
| Recorded not_run, final (cause registered) | 2 | E32 (analysis_error), E52 (method_not_validated) |
| Running | 1 | E44 (started 11:44:01) |
| Queued, normal driver | 25 | E01, E04, E05, E07, E09, E10, E11, E13, E14, E34, E35, E36, E39, E47, E48, E50, E51, E56, E57, E58, E59, E60, E64, E65, then E26 last |
| Queued, Sunday quiet window | 6 | E06, E29, E41, E46, E49, then E15 attempt 4 |

6 + 2 + 1 + 25 + 6 = 40. E43 and E63 stay registered not_run, holdout_sealed (42 in all).
**T6 item 1 stands at 8 of 40** with a final process status. B13 said 4 of 40 at 11:30.

Paid evidence lines: RP-031 stage 2 recorded (1); R-1..R-6 recorded, all T3 PASS (6). Nothing in the evidence lane is
running or queued.

## 2. Per-entry status

"Tracked" = the run folder is in MidiGenesis-out at b641bbc85. "Untracked" = on disk only, waiting for the next
15-minute backup. Manifest sha256 values are the `manifest_sha256` field of the summary file (first 8 and last 4 hex).

### 2.1 Paid evidence lines

| Line | Status | Evidence | Deviation / register |
|---|---|---|---|
| RP-031 stage 2 | recorded, PASS | `rp031/stage2/room.log` end lines "22:18:02 var-a end rc=0", "VAR DONE"; RUL §20.1 | DEV 32-35; REG open 1 (truncated-answer request ids) |
| R-1 R1-B2B4 | recorded, PASS (T3) | `rc1-supp/R1-endcheck.txt`; `rc1-supp/endcheck-summary.txt` sha256 54529eef...6b23 at 358c4f955 (08:55 EST); RUL §20.1 | DEV 36; key-1 -> key-2 once (RUL §20.2) |
| R-2 R2-A-low, -high-n6, -high | recorded, PASS | `R2-A-*-endcheck.txt` (3); endcheck-summary as above | DEV 36 |
| R-3 R3-C3-P001..P030 | recorded, PASS | `R3-C3-P0NN-endcheck.txt` (30); K07 amended 15394c207 | DEV 36; REG item 6 (P010 503) |
| R-4 R4-Clow, R4-Chigh | recorded, PASS | `R4-*-endcheck.txt`; RUL §4 (C-low 11 plan refused, ITT) | DEV 36 |
| R-5 R5-D2 + rank | recorded, PASS | endcheck-summary; RUL §3b (D1 audit 08:27:51-08:27:54) | DEV 36; REG open 2 (D1 command line, lead) |
| R-6 R6-C4-P001..P015 | recorded, PASS | `rc1-supp/room.log` "06:23:07 EST R6 END CLEAN; re-hash 46/46"; sentinel 499.00 at 08:22:19; RUL §2b | DEV 36, 37 (released room) |

The status lines exist in RUL §20.1, not yet as the BLK record section B21 §1 drafts (BLK has no "## Record" section
yet). That is XC-02a/b/c paperwork, not a run.

### 2.2 The 40 offline entries

| Entry (MG) | Status | Evidence (process only) | Deviation / register |
|---|---|---|---|
| E01 (772) | queued | no folder, no OPLOG line | - |
| E02 (783) | ran, complete | OPLOG 11:37:42-11:43:59 rc 0; E02-r2.txt status ran, exit 0, selfcheck pass; manifest 5aff0bd3...505c; **untracked** | DEV 42 (corpus entry, run as frozen) |
| E03 (784) | ran, complete | OPLOG 09:13:31-09:43:01 rc 0; E03-r2.txt ran, exit 0; manifest 101a6265...ada5; tracked (10,781 files, bundle split in 10 parts + sha256) | attempt 1 wrong_build (E03.txt, manifest 5d2e604e...7d0b) |
| E04 (770) | queued (normal queue, "after the current driver pass") | OPLOG 08:54:41 condition (d) lifted; OPLOG 11:30:14 "same HOLD (E29 E04)"; attempt 1 E04.txt wrong_build | DEV 42; RUL §19 (source c not_estimable) |
| E05 (771) | queued | no folder | - |
| E06 (775) | queued, quiet window | EXP 5.4; RUL §37 | - |
| E07 (774) | queued | no folder | DEV 42 |
| E08 (773) | ran, complete | OPLOG 08:51:35-09:13:31 rc 0; E08-r2.txt ran, exit 0; manifest 3db453c6...c837; tracked (16,190 files, bundle in 8 parts) | attempt 1 wrong_build |
| E09 (780) | queued | no folder | - |
| E10 (781) | queued | no folder | - |
| E11 (782) | queued | no folder | - |
| E13 (778) | queued | no folder | DEV 42 (corpus part declared not_estimable) |
| E14 (777) | queued | no folder | - |
| E15 (779) | queued, quiet window (attempt 4, last) | attempt 1 E15.txt wrong_build; attempt 2 E15-r2.txt dirty_tree (manifest 657d9048...efe1); attempt 3 OPLOG 21:44:23-01:00:26 rc 3, selfcheck_failed, runner timeout, no manifest; E15-r3.txt holds only "bundle ... would need zip64"; E15-r3 folder tracked (44,922 files) | RUL §5 (a), §37; REG open 5 |
| E17 (785) | ran, complete | OPLOG 11:30:22-11:37:14 rc 0; E17-r2.txt ran, exit 0; manifest a767b12a...83a7; **untracked** | attempt 1 wrong_build |
| E26 (825) | queued, last of the normal queue | no folder; EXP 5.1 | - |
| E29 (787) | queued, quiet window | OPLOG 11:30:14 HOLD | DEV 42 |
| E31 (788) | ran, complete | OPLOG 09:43:02-09:52:57 rc 0; E31-r2.txt ran, exit 0; manifest bf12a56d...7218; tracked (3,115 files) | RUL §42 (one material, one minor deviation, disclosed), §49 (exit 5 = script fault, minor); REG items closed; **not in DEV** |
| E32 (792) | recorded not_run, analysis_error | OPLOG 08:51:34 "E32 RECORDED not_run"; E32-r2.txt failed, exit 7, "analysis_error: RuntimeError"; manifest 8bf05724...c371; tracked (3,695 files); bundle.zip (375,654,142 bytes, sha256 4ff48fcd...9eef) split in 4 tracked parts + `bundle.zip.sha256`; whole zip excluded by `.git/info/exclude` | DEV 29 (part 2 not run), DEV 46 (re-analysis, exploratory; E32-r3-analysis tracked, 3,768 files) |
| E34 (793) | queued | no folder | - |
| E35 (794) | queued | no folder | - |
| E36 (797) | queued | no folder | - |
| E39 (822) | queued, after its primaries | no folder | - |
| E41 (798) | queued, quiet window | 3600 s per-call timeout | - |
| E42 (799) | ran, complete | OPLOG 11:37:15-11:37:42 rc 0 (27 s); E42-r2.txt ran, exit 0; manifest 3ec78063...70e5; **untracked** | - |
| E44 (801) | **running** | OPLOG 11:44:01 pre line; BINLOG 11:44:01 binary 07c1b190... = expected, manifest cddd8b152; E44-r2.txt empty | DEV 42 |
| E46 (802) | queued, quiet window | - | - |
| E47 (803) | queued | no folder | DEV 31 |
| E48 (804) | queued | no folder | DEV 42 (stored arm not runnable) |
| E49 (805) | queued, quiet window | 3600 s per-call timeout | - |
| E50 (806) | queued | no folder | - |
| E51 (808) | queued | no folder | - |
| E52 (809) | recorded not_run, method_not_validated | OPLOG 11:29:54 run_failed, 11:30:14 lead review, 11:32:37 "not_run stands (research rulings §38)"; E52-r2.txt failed, exit 7, "method_not_validated: cluster_bootstrap_ci below 12 clusters"; manifest 74c70124...07da; tracked (24,501 files); bundle (147,566,147 bytes, sha256 473bea03...e434) split in 2 tracked parts | RUL §38 (disclosure item); **no DEV item** |
| E56 (811) | queued | no folder | DEV 42 |
| E57 (812) | queued | no folder | DEV 42 |
| E58 (813) | queued | no folder | DEV 42 |
| E59 (815) | queued | no folder | DEV 42 |
| E60 (816) | queued | no folder | - |
| E64 (818) | queued | no folder | - |
| E65 (819) | queued | no folder | - |
| E43 (800) | not_run, holdout_sealed (outside the 40) | EXP 5.5; OD-R8-1 | - |
| E63 (817) | not_run, holdout_sealed (outside the 40) | EXP 5.5; OD-R8-1 | - |

Every run since 08:51 used binary 07c1b190... equal to the expected hash, manifest cddd8b152 (BINLOG), and run-root
HEAD 3b30d4a9b with record folded 43dd397e (OPLOG pre lines).

## 3. Discrepancies between B13 and the process records

1. **E52 is no longer running.** B13 (11:30) lists it as running. It ended at 11:29:54 and is recorded not_run (OPLOG
   11:32:37, RUL §38). B13 was written from the 09:52 file state.
2. **Ran count is 6, not 3.** E17, E42 and E02 ended after B13 was written. E44 is now running.
3. **E04 placement wording conflicts.** OPLOG 08:54:41 puts E04 back in the normal queue "right after the current driver
   pass" (B13, RUL §37 agree). OPLOG 11:30:14 says the driver resumed "with the same HOLD (E29 E04)". This is
   probably the same deferral, but the log should say so. Ask the lead for one line: E04 runs in the normal queue,
   before E26, not in the quiet window.
4. **T6-2b (E32-r2 bundle) is further along than B13 says.** B13 marks it "not started". The out-repo now holds
   `E32-r2/bundle.zip.sha256` (sha256, byte count, mtime and a "not in git ... kept on disk at this path" note) and the
   zip split into 4 tracked parts with `bundle.zip.parts.sha256`. What remains is research's exclusion note and
   closing REG open item 4. The same split was done for E03-r2, E08-r2 and E52-r2.
5. **exec2-experiments is not in the out-repo yet.** RUL §42 says the exec2 songs were "pushed to MidiGenesis-out at
   b641bbc85". Git shows `rc1/offline/exec2-experiments/` as **untracked** (0 tracked files). The folder was written
   at 11:41, after the 11:40:21 commit. It should be in the next backup. Re-check, and correct §42's sha when it is.
6. **The exec2 copy may be partial for E02.** Its README says E-02 was copied at 11:41 EST. OPLOG shows E02 running
   from 11:37:42 to 11:43:59, so the copy was taken mid-run. It covers E-02, E-03, E-17, E-31 and E-32. There is no
   E-08, E-42 or E-52 folder. Ask the lead to recopy E-02 after the run and say whether E08, E42 and E52 write songs
   (b20 request).
7. **Untracked bits in tracked folders.** `E52-r2/bundle-manifest.json` is untracked, though the E32-r2 and E03-r2
   copies are tracked. `E52-r2.txt` and `E52-r2/journal.jsonl` are modified since b641bbc85. The next backup should
   pick these up. Check it at T6-2a.
8. **D1 (disclosure merge) has moved.** The register addendum is merged (a6729d355, items 7-52). 9 items are still
   open, not the 7 B13 lists. Open 4 (bundle) can now close (item 4 above).
9. **Some disclosures are not in the deviation log.** E52's not_run (RUL §38, "a disclosure item") and E31's
   deviations (RUL §42 material and minor, §49 minor) are in the rulings and the register but have no DEV item. B13
   does not track either. RUL §5 says deviation rows for run faults are the lead's. Ask the lead whether a DEV row is
   due, or whether the register entry is enough.
10. **The BLK record section is not written yet.** B13 §5 items 1-4 (XC-02a/b/c, XC-03, XC-08 snapshot, XC-38) are
    drafted in B21 §1 but not appended to BLK.
11. **There is still no MG-1031 sweep script on research/paper** (no tracked file matching `sweep`/`1031` for it).
    B13 S1 stands at "not started".

## 4. Remaining conditions before T6 YES

Owner key: L = lead, R = research, PM, O = owner. "Earliest" is the earliest time the condition can close given the
quiet-window plan (RUL §37 and the BLK standing-GO amendment: the window starts after the paid lane's last line, which
is not before Sat 2026-12-12 23:59 EST; nothing else runs in it; the 15-minute backup pauses for it).

| # | Condition | Owner | Status now | Earliest close |
|---|---|---|---|---|
| C1 | Normal driver finishes: E44 running, then 25 queued (E04 included, E39 after its primaries, E26 last) | L | 9 of 34 non-quiet entries have ended or are running | Thu/Fri; must be before the window. E39 and E26 lengths are unknown |
| C2 | E04 queue placement logged as one unambiguous line (§3 item 3) | L | open | now |
| C3 | Paid lane's last line ends and "lock free" is logged (W1); RR, T1b, T2, O and MIDI all ended | L | T2 and MIDI lanes active (out-repo `midi/T2` changing) | Sat 12-12 23:59 EST (no plan16k start after 22:30, RUL §27) |
| C4 | XC-01: research quiet sent, all research agents stopped before the window | R | not started | at window start |
| C5 | Quiet window: E06, E29, E41, E46, E49, then E15 attempt 4. A failure is recorded not_run with its cause and counts (RUL §37) | L | not started | about Sun 12-13 05:00 EST if the window opens at midnight and runs about 5 h (B13). Likely later |
| C6 | T5 "window closed" acknowledgement; W5 no merge, gate or build in the window | R, L, PM | not started | right after C5 |
| C7 | Final out-repo backup push after the window: every offline folder and index tracked, "holdout paths 0"; the 15-minute backup resumes after T5 | L | 15-minute backups running (b641bbc85 11:40) | after C6 |
| C8 | T6-2b bundle route: research's exclusion note citing `E32-r2/bundle.zip.sha256` (and E52-r2's); close REG open 4 | R | lead side done (§3 item 4) | now |
| C9 | exec2-experiments tracked; E-02 recopied after its run; E08/E42/E52 song question answered (§3 items 5-6) | L | open | next backup (about 11:55) for tracking; recopy any time before C7 |
| C10 | T6-1c: research checks every offline status file (process fields only, without `result_outcome`); XC-09 | R | 0 of 8 final statuses checked | the 8 now; the rest as they land; the 6 quiet ones after C6 |
| C11 | T6-3 / XC-08 spend snapshot committed (B21 §1), including the RP-031 stage 1 wire sum or "stage 1 not reconciled" | R | values exist; not committed | now |
| C12 | XC-02a/b/c, XC-03, XC-38 record section appended to BLK (B21 §1), blanks filled from the end-check files | R | drafted, not appended | now. The D1 command line (L, REG open 2) changes no check |
| C13 | T6-4b / XC-10: hash stage 1, stage 2, rc1-supp folders against their indexes | R | not started | now (paid folders); offline folders after C7 |
| C14 | T6-4a / XC-06: bin-root against cddd8b152, 46/46, one compare covering the quiet window | L records, R verifies | block-end re-hashes recorded | after C6 |
| C15 | MG-1031 sweep (S1): script written and tested on a planted placeholder; run on the C7 commit; PASS needs a non-zero scanned count equal to an independent `git ls-files ... \| grep -iv holdout` count (RUL §37 and its §38 update) | R writes and runs; L removes any hit; O rotates any key | script not written | script now; run after C7 (Sun) |
| C16 | XC-04 merge of main into research/paper; deviation items byte-equal to main | R | not started (dry pass possible now) | now as a dry pass; redo on Sunday if main moves |
| C17 | XC-05 governance/docs ctest through the test token, try mode, rc 0 with a fresh log | R | not started | after the runs (after C6), needs C16 |
| C18 | Disclosure register: E15 attempt 4 (open 5), the lead facts (opens 1, 2, 3, 6), O pre-GO checks (open 7); a DEV row decision for E52 and E31 (§3 item 9) | R; L owes facts | 9 open | open 5 after C5; the rest now. Not a T6 item by X06's text, but T6 cites the register |
| C19 | Deviation item 41's order wording ("the quiet window, then MIDI") gets a run note: the window is after Sat (BLK amendment) | R drafts, L/PM | open | now |
| C20 | T6 sent on a named research/paper sha, citing XC-01..XC-10 (B21 §2 template) | R sends, PM relays | not started | after C1-C17 |

**Earliest T6 YES:** Sun 2026-12-13 about 08:00 EST, as B13 says. That needs the window to open at Sat 23:59, the six
quiet runs to take about 5 h, and C7, C10, C13-C15, C17 and C20 to take about 3 h after it. Likely: Sun 11:00-15:00
EST. Everything in rows C2, C8, C9, C11, C12, C16 (dry), C18 (non-quiet parts) and C19, and the paid-folder half of C13,
can close before Saturday, so only the window-bound rows are left for Sunday.

## 5. Risks visible in the records

- E15 attempt 4 may hit the zip64 bundle error again (E15-r3.txt). The lead should confirm the bundle step handles
  zip64 or splits before Sunday.
- Bundles over 100 MB: the lead's split (E03, E08, E32, E52) works. E26 and other large entries need the same split
  before C7, or pushes stop again.
- The ran entries' summary files carry `result_outcome`. Any checker that reads these files for T6-1c must exclude
  that field to stay outcome-blind.
