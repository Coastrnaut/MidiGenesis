# B13: T6 readiness tracker, refreshed (2026-12-10, about 11:30 EST)

Doc-only research agent. Nothing was built, run, spent, committed or edited except this file. Status comes from
committed research files on `research/paper` (head 41d4e10dd), `main`'s deviation log (main 1c5fcbf2a), and the
status files in `C:/GIT/MidiGenesis-out/rc1/offline/` (operator.log, file time 09:52; `Exx.txt` process fields
`status` and `outcome` only). No result value, outcome, adherence value, rank, song or metric was read or is stated.
No holdout path was opened, listed or searched.

## 0. What T6 is

- T6 is research's written "experiments done" verdict (template T6 in `rc1-supplement-block-checks.md`, BLK).
- Its five items are in X06 ("Experiments done gate", `x06-research-closeout-checklist.md` lines 29-36).
- The "before" rows it cites are XC-01, XC-02a/b/c, XC-03, XC-04, XC-05, XC-06, the XC-08 snapshot and the XC-10
  snapshot (X06 lines 47-50).
- It lets Round 8 merge into main and gates resume (CLAUDE.md, "Freeze transition", amendment 2026-12-09 ~20:45 EST;
  deviation item 41 on main).
- Item 41 adds two words to check in the verdict: the custody and evidence-spend snapshots are "clean".
- Not T6 items: RR, T1b, T2 and lane O (deviation items 43-45 and protocol O). They are exploratory and reopen no
  evidence line. They must still have ended before the quiet window starts, because nothing else may run then.

Sources used below: A4 = `agents-1210/a4-offline-and-closeout-tracker.md`; A1 = `agents-1210/a1-rc1-analysis-status.md`;
RUL = `rulings-2026-12-10.md`; S1 = `steer13/s1-rc1-evidence.md`; B8 = `agents-1210b/b8-disclosure-addendum-merged.md`;
OPLOG = `MidiGenesis-out/rc1/offline/operator.log`; DEV = main `docs/lab/paper/deviations.md`.

## 1. Changes since A4 (08:55) and A1 (09:00)

- The offline driver resumed at 08:51:34 EST (OPLOG; RUL §19).
- E32 is recorded not_run, analysis_error, at 08:51:34. Deviation item 46 is on main (ca639d7ac). The corrected-build
  re-analysis was run and verified by research (RUL §29). Its result is not restated here.
- E08, E03 and E31 have run. Each `Exx-r2.txt` says `status: ran`, `outcome: complete` (file times 09:13, 09:43,
  09:52). Research has not yet checked them (XC-09).
- E52-r2 started 09:52:59. Its summary file is still empty. Its folder last changed at 10:38.
- **E04 is back in the normal queue, not the quiet window.** OPLOG 08:54:41: condition (d) lifted (RUL §19); "the hold
  was the corpus condition, not load", so E04 "runs right after the current driver pass". A1 and S1 still say "7 in the
  quiet window". The correct number is 6.
- The nine corpus entries are released by deviation item 42. OPLOG 08:54:41 now logs it.
- XC-02a/b/c are done in substance on a commit: block status table RUL §20.1, fit log RUL §20.3, reserved amounts
  RUL §20.4 and §24.
- The MG-1031 sweep now has a written brief (RUL §19).
- The merged disclosure addendum is drafted (B8, items 7-34). It is not yet merged into `rc1-disclosure-register.md`.
- MidiGenesis-out automatic backups run every 15 minutes again. The last is 78434d178 at 11:25 EST, "holdout paths 0".
  `rc1/offline/E32-r2/bundle.zip` is still kept out by `.git/info/exclude` and is not tracked.

## 2. Offline count (T6 item 1)

| State | n | Entries |
|---|---|---|
| Ran, outcome complete (process field; research check pending) | 3 | E08, E03, E31 |
| Recorded not_run (final) | 1 | E32 (analysis_error) |
| Running | 1 | E52 (since 09:52:59) |
| Queued, normal driver | 29 | the other non-quiet entries, E04 included (after the current pass); E39 after its primaries; E26 last |
| Queued, Sunday quiet window | 6 | E06, E29, E41, E46, E49, then E15 attempt 4 |

4 + 1 + 29 + 6 = 40. E43 and E63 stay registered not_run, holdout_sealed, for 42 in all.
**T6 item 1 stands at 4 of 40.**

## 3. The checklist

Status words: **done**, **in progress**, **blocked**, **not started**. "Sun QW" means it depends on Sunday's quiet window.

### 3.1 The five T6 items

| # | Condition | Source | Status | Owner | What closes it | Dependencies |
|---|---|---|---|---|---|---|
| T6-1a | Stage 2 recorded | X06:31; BLK T6 item 1 | done | lead (run), research (record) | Ended 22:18:02 EST 12-09; PASS in RUL §20.1 | none |
| T6-1b | R-1..R-6 recorded, each with a status line | X06:31; BLK T6 item 1 | done | lead, research | RUL §20.1 table (all T3 PASS); R-5 D1 RUL §3b; R-6 RUL §2b | XC-02c (see 3.2) |
| T6-1c | All 40 RC1 offline entries recorded | X06:31; DEV 41 | in progress (4 of 40) | lead runs, research checks | 29 queued entries run on the driver; E52 ends; 6 run in the quiet window; each has an `Exx.txt` with a final status | **Sun QW** (6 entries); E43/E63 stay not_run holdout_sealed and are outside the 40 |
| T6-2a | Every evidence block-end commit and offline record saved to MidiGenesis-out with its sha256 index | X06:33; BLK T6 item 2 | in progress | lead (pushes), research (checks) | A final backup commit after the window that holds every offline folder and index; research lists it against the 40 | **Sun QW** (quiet-entry folders); backups; **E32-r2 bundle.zip gap** (T6-2b) |
| T6-2b | E32-r2/bundle.zip (358 MB) has a stated route | B8 item 23; A4 §5.3; A1 §4 | not started | lead, research rules | Its sha256 recorded in the index, the file kept on disk outside git with the storage place named, or a split archive; research writes the exclusion note | backups; disclosure register merge (B8 item 23) |
| T6-2c | Holdout path check returns 0 | X06:34; BLK T6 item 2 | in progress | lead, research | The final backup commit says "holdout paths 0" and research's own check agrees | backups; MG-1031 sweep uses the same exclusion |
| T6-3 | Evidence spend snapshot: `spend-total` plus wire-log sum per evidence line, equal | X06:35; XC-08 (snapshot part); DEV 41 "clean" | in progress | research | Commit the R-6 end snapshot (spent 219.371478, reserved 0.137250, room 279.491272) with the per-line wire sums of A2 and RUL §20.2, RR and MIDI kept apart (A1 F7) | none (the values exist; only the record is owed) |
| T6-4a | Custody: bin-root against cddd8b152, 46 of 46 | X06:36; XC-10 (snapshot part) | in progress | lead records, research verifies | One compare after the window; block-end re-hashes 46/46 are already recorded (RUL §2b, DEV 41) | **Sun QW** (the window must be covered) |
| T6-4b | Custody: every evidence run folder against its MANIFEST or index | X06:36; XC-10; A1 P2 | not started | research | Research hashes stage 1, stage 2, rc1-supp and all offline folders against their index | Paid folders: can start now. Offline folders: after **Sun QW**. No hashing during the window |
| T6-5 | Written verdict on a named research/paper SHA, citing the "before" items | X06:37; BLK T6 | not started | research sends, PM relays | All rows of 3.1 and 3.2 met | everything above |

### 3.2 The "before" rows T6 cites

| Id | Condition | Source | Status | Owner | What closes it | Dependencies |
|---|---|---|---|---|---|---|
| XC-01 | "Research quiet" (T1) at the window start: no research agent, build, token, hash or `find` | X06:115; BLK amendment item 2 | not started | research | Starts automatically at the logged "lock free" after the paid lane's last line (or Sat 23:59 EST, whichever is later) | **Sun QW**; all research agents stopped first |
| XC-02a | Stage 2 close check on a commit, with the reserved-amount exception | X06:116; A1 F5 | in progress (substance in RUL §20.1, §20.4, §24) | research | One BLK record line citing §20.1/§20.4, as RUL §19 asks | none |
| XC-02b | T2 fit log on a commit | X06:117 | in progress (restated in RUL §20.3) | research | The same BLK record line | none |
| XC-02c | Per-block checks R-1..R-6, one status line each | X06:118 | in progress (table in RUL §20.1) | research; lead owes D1 command line (RUL §20.9 (c)) | BLK record table; D1 exact command line from the lead | none |
| XC-03 | Released-room report and "last evidence line has ended" | X06:119; BLK T4 | in progress (room 279.491272 ruled, RUL §20.2) | research | A dated message record. It should say RR (item 45) is not an evidence line | none |
| XC-04 | Merge main into research/paper; re-read deviations items 32-46 | X06:125 | not started | research | One merge commit, no conflict, items byte-equal to main | Main is between gates now (no full gates until T6). Must be redone if main changes before T6 |
| XC-05 | Governance/docs ctest on the merged branch through the test token, try mode | X06:126 | not started | research | rc 0 with a fresh log (rc 2 = not run) | "Only after the runs", so after **Sun QW**; needs XC-04 and a refreshed Release tree |
| XC-06 | Per-window custody (46/46, Qt listing, freeze-env) | X06:132 | in progress (block ends recorded) | lead records, research verifies | One compare per window, including the quiet window | **Sun QW** |
| XC-08 | Evidence spend snapshot (snapshot part) | X06:134 | in progress | research | As T6-3 | none |
| XC-10 | Custody snapshot (snapshot part) | X06:136 | not started | research, lead | As T6-4a/b | **Sun QW** |
| XC-38 | Quiet-window list is five entries everywhere (BLK K14 still names three) | X06:189; A1 F9 | in progress | research | Fix BLK K14 and the X06 quiet-window row wording (Sunday, five entries) | none |

### 3.3 Other conditions T6 depends on

| Id | Condition | Source | Status | Owner | What closes it | Dependencies |
|---|---|---|---|---|---|---|
| W1 | Paid lane's last line ended and "lock free" logged | BLK amendment item 2; DEV 41 | in progress (lanes run until Sat 23:59 EST; no plan16k start after Sat 22:30, RUL §27) | lead | The last line ends | Starts the window. RR, T1b, T2, O and MIDI must all have ended |
| W2 | Non-quiet driver finished before the window | EXP 5.4; A4 §6.1 | in progress (4 of 34 done, E52 running) | lead | The driver ends, E26 last | Otherwise the window waits, because nothing else may run |
| W3 | Quiet window: E06, E29, E41, E46, E49, then E15 attempt 4 | RUL §5; BLK amendment | not started | lead | All six end, or the break is logged | **Sun QW**. E41 and E49 have 3600 s per-call timeouts |
| W4 | T5 "window closed" acknowledgement | BLK T5 | not started | research | Lead's "window closed" time; research states whether all six ran | **Sun QW** |
| W5 | No merge, gate or build in the window | X06 gates; DEV 41; BLK T6 last line | not started | lead, PM | Confirmed in T6 | **Sun QW** |
| S1 | Final MG-1031 secret sweep, 0 matches outside listed placeholders | RUL §19 | not started (brief written; no script yet) | research runs a read-only `python -I` script; lead removes any hit; owner rotates any key | A dated sweep section in the rulings file, with scanned shas and file counts | After Sat 23:59 EST; research runs nothing in the window, so in practice after **Sun QW** and after the final backup push |
| B1 | Final out-repo backup push after the window | X06:33 | not started | lead | Commit with the quiet-window folders, "holdout paths 0" | **Sun QW**; must come before S1 (S1 scans origin/main) |
| D1 | Disclosure register merge (B8 into `rc1-disclosure-register.md`) | RUL §20.8 | in progress (draft ready; 7 items open, B8 "Still open") | research; lead owes 4 of the 7 facts | Merge commit. Not a T6 item by the X06 text, but B8 item 23 (bundle) feeds T6-2b, and items 19-20 need the quiet-window facts | **Sun QW** for B8 items 19 (E15) and 20 (E04 placement, now logged) |
| D2 | Lead facts owed | RUL §20.9; B8 "Still open" | in progress | lead | (a) origin of the 0.130600/0.137250 holds; (b) per-entry paid-line overlap list for entries before the E04 pass; (c) D1 command line; stage-2 truncated-answer request ids; T2 refusal times | none. Only (c) touches a T6 "before" row (XC-02c) |

## 4. Critical path to T6

1. Non-quiet driver ends (W2). 29 entries are queued and E52 is running. Pace so far: about 10-95 minutes per entry.
   It should end well before Saturday night, but E39 and E26 come last and their length is not known.
2. Paid lane ends at or after Sat 12-12 23:59 EST, and "lock free" is logged (W1). This is the fixed floor.
3. Research quiet starts at once (XC-01). Research agents are stopped before it.
4. Quiet window runs E06, E29, E41, E46, E49, then E15 attempt 4 (W3). Length unknown. E15 alone took 3 h 16 min
   under load before it timed out.
5. "Window closed" and T5 (W4).
6. Lead's final out-repo backup push (B1), with the E32-r2 bundle route already settled (T6-2b).
7. MG-1031 sweep (S1) on that commit, then the custody hashes for the offline folders (T6-4b, XC-10), the final
   bin-root compare (T6-4a, XC-06), and research's check of all 40 statuses (T6-1c).
8. XC-04 merge of main (again, if main moved), then XC-05 through the test token.
9. T6 sent on a research/paper SHA (T6-5).

**Earliest plausible T6: Sun 2026-12-13 about 08:00 EST**, if the window starts near midnight, the six entries take
about 5 hours, and steps 6-9 take about 3 hours. A more likely time is Sunday 11:00-15:00 EST. Steps 6-9 are short only
if everything else in section 5 is done before Saturday.

Risks on the path:
- **E15 attempt 4 may fail the same way.** Attempt 3's summary failed with "bundle ... would need zip64". If attempt 4
  writes a large bundle, its summary may fail again. The lead should check this before Sunday.
- **A failed quiet entry.** No ruling yet says whether a quiet entry that fails (E15 attempt 4 included) counts as
  "recorded not_run with a cause", as E32 did, or blocks T6 (S1 open question 5).
- **Large bundles block pushes.** A bundle over 100 MB stopped every push for about 7.7 h on 12-10 (B8 item 23).
  E26 and other bundle entries could do the same.
- **The 15-minute automatic backup** commits and hashes. It must be paused for the quiet window and restarted after.
- **The sweep could pass on nothing.** RUL §26 notes that with Git 2.55.0 the plain holdout exclude pathspec after a
  directory returns 0 files. The sweep must use the §26 form, and its pass rule should require a non-zero scanned file
  count.
- **Deviation item 41 still lists the old order** ("the quiet window, then MIDI"). The owner's "Move it after Sat"
  (BLK amendment) is the current order. A run note should say so.

## 5. What research can do now at zero cost

Each is doc-only or read-only, outside the quiet window, with no token, build or spend.

1. Write the XC-02a/b/c record lines into BLK, citing RUL §20.1, §20.3, §20.4 and §24 (RUL §19 asks for this).
2. Write the XC-03 message record: room 279.491272 at R-6 end; the last evidence line (R-6) ended 06:23:03 EST 12-10;
   RR, T1b, T2 and O are not evidence lines (items 43-45).
3. Commit the XC-08 / T6-3 snapshot from the R-6 end `spend-total` and the A2 per-line wire sums.
4. Fix XC-38: BLK K14 and the X06 quiet-window rows to "Sunday, five entries" (A1 F9).
5. Rule now, before any quiet entry runs: a quiet entry that ends failed after a clean start is recorded not_run with
   its cause, and there is no attempt 5 for E15. Say whether T6 item 1 counts such an entry.
6. Rule the E32-r2 bundle route: sha256 in the index, file kept on disk outside git, place named. Research can hash
   the 358 MB file now (read-only) for the note.
7. Write the MG-1031 sweep script (`python -I`, read-only, counts and paths only), with the §26 pathspec form and a
   non-zero file count in the pass rule. Test it on a planted placeholder file in a scratch folder.
8. Hash the paid-lane evidence folders (stage 1, stage 2, rc1-supp) against their indexes for T6-4b (A1 P2). Only the
   offline folders then wait for Sunday.
9. Check the finished offline entries' status files as they land (E08, E03, E31 now; process fields only), so XC-09
   and T6-1c are short on Sunday.
10. Merge B8 into `rc1-disclosure-register.md`, leaving items 19, 23 and the "Still open" list marked open.
11. Fill the T6 template text with everything except the quiet-window and final-backup values.
12. Draft the run note for deviation item 41's order wording, and the correction to A1/S1's "7 in the quiet window"
    (now 6; E04 is in the normal queue per OPLOG 08:54:41).
13. Do XC-04 now (main is between gates) as a dry pass, and repeat it on Sunday if main moves.

Not now: XC-05 (after the runs, through the test token), the sweep run itself (after Sat 23:59 and after the final
push), and any hashing or agent work inside the window.
