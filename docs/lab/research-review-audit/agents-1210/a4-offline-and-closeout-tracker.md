# A4: RC1 offline entries and research closeout steps, status tracker (2026-12-10, about 08:55 EST)

Research agent, doc-only. Read on `research/paper` at 9fb36c46a and on main (`git -C C:/GIT/MidiGenesis log`). Run
status comes only from status files in `C:/GIT/MidiGenesis-out/rc1/offline/` (operator.log, operator-binary.log,
`Exx.txt` summaries, `_env/` names) at their file times. No result value, song or music output was opened. No path
naming the holdout was opened, listed, searched or hashed. This file changes no ledger, record, deviation row or plan.

## 1. Sources

| Key | Path |
|---|---|
| EXP | docs/lab/paper/experiments.md, sections 5 (42 entries), 5.4 (order and start condition), 5.5 (E43, E63) |
| X06 | docs/lab/research-review-audit/x06-research-closeout-checklist.md (XC-01..XC-38, "Experiments done gate") |
| BLK | docs/lab/research-review-audit/rc1-supplement-block-checks.md (section 7.0 steps; T1-T6; standing GO and amendment) |
| RUL | docs/lab/research-review-audit/rulings-2026-12-10.md (1f7e42698, 08:24 EST; section 5 offline lane; 2b R-6 T3/T4) |
| DISC | docs/lab/research-review-audit/rc1-disclosure-register.md (execution-root addenda; L41-L43 source) |
| OPLOG | C:/GIT/MidiGenesis-out/rc1/offline/operator.log (last line 2026-12-10 01:07:50 EST; file time 01:07) |
| BINLOG | C:/GIT/MidiGenesis-out/rc1/offline/operator-binary.log (last line 2026-12-10 01:00:28 EST, E32, binary 07c1b190... = expected, manifest cddd8b152) |
| DEV42 | main docs/lab/paper/deviations.md item 42 (74acb434b, 2026-12-09 21:47 EST): E02, E04, E07, E13, E29, E44, E48, E56, E57, E58, E59 run as frozen |
| FROZEN | `git show 3190b5597:scripts/experiments/frozen.json`: 42 entry ids |
| PROP | research/paper:docs/lab/research-review-audit/rev11-manuscript-proposals.md; rev-integration-log-3.md ("Held for post-run fill") |

## 2. Lane state at 08:55 EST

- **No offline entry has a valid run of record yet.** Every attempt so far ended refused, failed or timed out.
- **The driver has been halted since 01:07:50 EST** (OPLOG: "E32 did not run of record (outcome run_failed); HALT for
  lead review"). Nothing in `rc1/offline/` changed after 01:07, and BINLOG has no invocation after 01:00:28. So no
  entry is running by the files. Process state was not checked.
- **The research rulings unblocked the resume at 08:24 EST** (RUL section 5, commit 1f7e42698): "The driver resumes
  with E08, E03, E31, E52, E17, E42 and the rest. E04 stays HELD (condition d)." No resume line has reached OPLOG yet.
- **Attempt history** (OPLOG):
  - Attempt 1, 21:09:26-21:09:52 EST. E15, E04, E32, E08, E03, E31, E52 and E17 were refused with `wrong_build` (runner
    exit 7). Each `Exx.txt` says outcome run_failed, result not_run. The log first wrote rc 0, and a correction line was
    added at 21:10:49. The driver stopped before E42 (stop file at 21:09:52).
  - Attempt 2, 21:37:35. E15-r2 was refused with `dirty_tree`.
  - Attempt 3, 21:43:42. Run from rc1-exec2 at 3b30d4a9b. The log line says "11 corpus entries HELD".
    - E15-r3 ran 21:44:23-01:00:26 and ended rc 3, selfcheck_failed, "runner timeout", with no manifest.
    - E04 was HELD at 01:00:27.
    - E32-r2 ran 01:00:27-01:07:50 and ended run_failed, not_run, `analysis_error: RuntimeError`.
- **The MidiGenesis-out custody copy has a gap.**
  - The backup commit 235d633f (08:48 EST) leaves out `rc1/offline/E32-r2/bundle.zip`. At 358 MB it is over GitHub's
    100 MB limit, so it stays on disk only.
  - `E15-r3.txt` holds only "error: bundle of E15-r3 would need zip64", so E15-r3 has no summary JSON.
  - Both affect "experiments done" item 2 (every offline record saved to MidiGenesis-out with its sha256 index).

## 3. The 42 entries (40 to run)

Groups: **NQ** = one of the 35 non-quiet entries, which run beside the paid lane in frozen.json matrix order, with
E26 last (EXP 5.4). **QW** = quiet window, Sunday, with nothing else on the machine (BLK standing-GO amendment).
**HS** = holdout entry, registered not_run (EXP 5.5). **C42** = a corpus entry under deviation item 42.

Status words: **recorded** (an outcome of record exists), **running**, **queued**, **held**, **not_run** (a final
recorded status).

| Entry | MG | Group | Status | Evidence (path, time EST) | Next action (who) |
|---|---|---|---|---|---|
| E01 | MG-772 | NQ | queued | No folder or OPLOG line | Driver run after the resume (lead) |
| E02 | MG-783 | NQ, C42 | queued | No folder. OPLOG 21:43:42 "11 corpus entries HELD". DEV42 lets it run as frozen | Lead confirms it is released under item 42, then runs it (lead) |
| E03 | MG-784 | NQ | queued (attempt 1 refused) | rc1/offline/E03/, E03.txt: wrong_build, not_run, 21:09:39-21:09:42 | Rerun as E03-r2. It is second in the resume order (lead) |
| E04 | MG-770 | NQ, C42 | **held** | OPLOG 01:00:27 "E04 HELD (research condition d: corpus sources)". Attempt 1 refused: E04.txt wrong_build, 21:09:29-21:09:31. RUL 5 "E04 stays HELD (condition d)" | Lift or dispose of condition (d). Its text is not committed on research/paper (see section 5) (research, PM) |
| E05 | MG-771 | NQ | queued | No folder | Driver (lead) |
| E06 | MG-775 | QW | queued (quiet window) | EXP 5.4. BLK amendment: Sunday | Runs in the window after T1 (lead) |
| E07 | MG-774 | NQ, C42 | queued | As E02 | As E02 (lead) |
| E08 | MG-773 | NQ | queued (attempt 1 refused) | E08.txt wrong_build, 21:09:35-21:09:38 | First in the resume order, as E08-r2 (lead) |
| E09 | MG-780 | NQ | queued | No folder | Driver (lead) |
| E10 | MG-781 | NQ | queued | No folder | Driver. Guard fields are needed at fill time (XC-14) (lead) |
| E11 | MG-782 | NQ | queued | No folder | Driver (lead) |
| E13 | MG-778 | NQ, C42 | queued | As E02. DEV42 declares the whole entry's corpus part not_estimable (pre-run declaration) | As E02 (lead) |
| E14 | MG-777 | NQ | queued | No folder | Driver (lead) |
| E15 | MG-779 | moved to QW | **queued for the quiet window (attempt 4)** | Three attempts: 1 E15.txt wrong_build 21:09:26; 2 E15-r2.txt dirty_tree 21:37:35; 3 OPLOG E15-r3 21:44:23-01:00:26, rc 3, selfcheck_failed, runner timeout, no manifest. E15-r3.txt holds only the zip64 bundle error. RUL 5 (a): attempt 4 runs after the five quiet entries | Lead runs attempt 4 in the window. Research puts attempts 1-3 and their causes in the status line and the disclosure (XC-23) |
| E17 | MG-785 | NQ | queued (attempt 1 refused) | E17.txt wrong_build, 21:09:49-21:09:51 | Resume order item 5 (lead) |
| E26 | MG-825 | NQ (last) | queued | No folder. EXP 5.1: last of the 35, after every bundle and E39 | Runs last of the NQ entries (lead) |
| E29 | MG-787 | QW, C42 | queued (quiet window) | EXP 5.4. DEV42 | Window (lead) |
| E31 | MG-788 | NQ | queued (attempt 1 refused) | E31.txt wrong_build, 21:09:42-21:09:45 | Resume order item 3 (lead) |
| E32 | MG-792 | NQ | **not_run, analysis_error** | OPLOG E32-r2 01:00:27-01:07:50: run_failed, not_run, "analysis_error: RuntimeError", manifest.json 8bf05724...c371. Attempt 1 E32.txt wrong_build 21:09:32. RUL 5 agrees: deterministic on the frozen build, recorded not_run | The lead files the Round 8 defect item and the deviation row (not on main yet: item 43 is reserved for T2, item 44 is T1b). Research cites it in XC-09 and XC-14. Part 2 was declared not run before the runs (DEV 29) |
| E34 | MG-793 | NQ | queued | No folder | Driver (lead) |
| E35 | MG-794 | NQ | queued | No folder | Driver (lead) |
| E36 | MG-797 | NQ | queued | No folder | Driver (lead) |
| E39 | MG-822 | NQ | queued | No folder. Runs after its listed primaries (EXP 5.1) | Driver, after its primaries (lead) |
| E41 | MG-798 | QW | queued (quiet window) | EXP 5.4. 3600 s per-call TIMEOUT (DISC) | Window (lead) |
| E42 | MG-799 | NQ | queued | Never reached. The driver stopped before E42 at 21:09:52. RUL 5 names it sixth in the resume order | Driver (lead) |
| E43 | MG-800 | HS | **not_run, holdout_sealed** | EXP 5.5. OD-R8-1 | Confirm from the run list at inventory close (XC-09, XC-14) (research) |
| E44 | MG-801 | NQ, C42 | queued | As E02 | As E02 (lead) |
| E46 | MG-802 | QW | queued (quiet window) | EXP 5.4. Process snapshots at start and end | Window (lead) |
| E47 | MG-803 | NQ | queued | No folder | Driver (lead) |
| E48 | MG-804 | NQ, C42 | queued | As E02. DEV42: the stored arm is not runnable at 3190b5597 | As E02 (lead) |
| E49 | MG-805 | QW | queued (quiet window) | EXP 5.4. 3600 s per-call TIMEOUT | Window (lead) |
| E50 | MG-806 | NQ | queued | No folder | Driver (lead) |
| E51 | MG-808 | NQ | queued | No folder | Driver (lead) |
| E52 | MG-809 | NQ | queued (attempt 1 refused) | E52.txt wrong_build, 21:09:46-21:09:48 | Resume order item 4 (lead) |
| E56 | MG-811 | NQ, C42 | queued | As E02. Corpus part not_estimable (DEV42) | As E02 (lead) |
| E57 | MG-812 | NQ, C42 | queued | As E56 | As E02 (lead) |
| E58 | MG-813 | NQ, C42 | queued | As E56 | As E02 (lead) |
| E59 | MG-815 | NQ, C42 | queued | As E02 | As E02 (lead) |
| E60 | MG-816 | NQ | queued | No folder | Driver (lead) |
| E63 | MG-817 | HS | **not_run, holdout_sealed** | EXP 5.5. OD-R8-1 | As E43 (research) |
| E64 | MG-818 | NQ | queued | No folder | Driver (lead) |
| E65 | MG-819 | NQ | queued | No folder | Driver (lead) |

## 4. Counts

Of the 40 entries to run:

| Status | n | Entries |
|---|---|---|
| Recorded, valid run of record | 0 | - |
| Recorded not_run (final) | 1 | E32 (analysis_error) |
| Running | 0 | none by the files (no change since 01:07:50) |
| Held | 1 | E04 (condition d) |
| Queued, non-quiet (driver) | 32 | the 35 NQ less E04, E15 and E32. Includes the 9 NQ corpus entries E02, E07, E13, E44, E48, E56, E57, E58, E59 |
| Queued, quiet window (Sunday) | 6 | E06, E29, E41, E46, E49, then E15 attempt 4 |

1 + 1 + 32 + 6 = 40. There are also 2 registered not_run entries, E43 and E63 (holdout_sealed), for 42 in all.
Before any entry ran, 8 entries were refused under `wrong_build`, and E15 once more under `dirty_tree`.

**The experiments-done gate, item 1 ("all 40 recorded"): 1 of 40.** It cannot close before Sunday's quiet window,
because 6 runs sit there, E15 included. It also needs E04 resolved.

## 5. Points to confirm with the lead or the PM

1. **Condition (d) for E04.** Its text is not found in any committed file on research/paper or main. The only sources
   are OPLOG 01:00:27 ("research condition d: corpus sources") and RUL 5. Research needs to state the condition and
   what lifts it, or E04 is recorded as not_run with a reason. Until then it blocks 40 of 40.
2. **The other nine NQ corpus entries.** They were HELD at 21:43:42, before item 42 reached main at 21:47. OPLOG has
   no release line. RUL 5's "and the rest" implies a release. The lead's resume line should say so.
3. **E32-r2/bundle.zip (358 MB)** is not in the MidiGenesis-out commit. **E15-r3** has no bundle and no summary.
   Gate item 2 needs a stated route for each: a hash in the index with the file kept on disk, or a split archive.
4. **E32's deviation row and defect item** are owed by the lead. They are not on main yet.
5. **Matrix order after E42** is not in any file research has. The driver's own list governs.

## 6. Research's remaining closeout steps, in order

Status as of 08:55 EST. "Before" means the step must finish before the first Round 8 merge into main (X06 merge
column). The X06 rows that are not named here keep their X06 order and state.

### 6.1 Inside the run window (now until Sat 2026-12-12 23:59 EST, then the quiet window on Sunday)

| # | Step | Needs | Who acts | State | Before |
|---|---|---|---|---|---|
| 1 | XC-02a stage 2 close check | Lead's stage-2 evidence | Research checks | No committed status line found on research/paper. R-1 ran, so the lead's pre-R-1 message was taken as passing. Record a line at XC-09 | before |
| 2 | XC-02b fit log (T2) | S0, R0, CAPS, allocations | Research | Not found as a committed T2. Record it with XC-09 | before |
| 3 | XC-02c per-block checks R-1..R-6 | Lead's per-block evidence. End-check files exist in MidiGenesis-out/rc1-supp (R1-endcheck.txt ... R6-C4-P0nn-endcheck.txt) | Research audits after the fact (standing GO) | Partial. R-6 T3 PASS (RUL 2b). R-5 D1 PASS (RUL 3b). R-4 C-low ruled (RUL 4). R-1 to R-5 have no committed BLK-section-6 status lines | before |
| 4 | XC-03 / T4 released room | spend-total after R-6 | Research | Done in RUL 2b: room 279.491272 USD (499.00 - 219.371478 - 0.137250 held). The formal T4 message text is not found committed. The 150.00 RR replication cap (9fb36c46a) is drawn from it | before |
| 5 | XC-38 fix BLK K14 to the five quiet entries | - | Research | Partial (K14 still names three) | before |
| 6 | The offline lane resumes (E08, E03, E31, E52, E17, E42, ...). E04 resolved (section 5 item 1) | Lead's resume. Research's statement of condition (d) | Lead runs. Research rules | Ruled 08:24; not resumed by the files | before (gate item 1) |
| 7 | **T1 "research quiet"** (XC-01) | The paid lane's last line ended (or Sat 23:59 EST, whichever is later) and "lock free" logged. Research's agents stopped | Research sends (it starts automatically at that time, BLK amendment item 2) | Open (Sunday) | before |
| 8 | Quiet window: E06, E29, E41, E46, E49, then E15 attempt 4 | No paid line, no gate, no build, no agents | Lead | Open (Sunday) | before |
| 9 | **T5 window-closed acknowledgement** | The lead's "window closed" with its time | Research sends. It states whether all six ran or the window broke | Open | before |

### 6.2 After the paid lane and the window

| # | Step | Needs | Who acts | State | Before |
|---|---|---|---|---|---|
| 10 | **Final MG-1031 secret sweep** after Sat 23:59 EST | The last paid line has ended. All run folders are pushed | Lead runs, research reviews (by research's reading) | Open. No committed text defines this sweep on research/paper, main or round8/integ. MG-1031 is "F10-a Boundary secret scanner replacing regex redaction" (round8/integ ledger, state pending, "Start: PRE (branch only; merge after X06)"). Before relying on it, the sweep's tool, scope (MidiGenesis-out and evidence folders, holdout excluded) and pass rule need a written brief | research reading: before item 2 of the gate (records pushed) |
| 11 | XC-04 merge main into research/paper; re-read deviations items 32-44 | Main between gates | Research | Open | before |
| 12 | XC-05 gov/docs ctest through the test token (try mode; rc 2 = not run) | The XC-04 merge; a refreshed Release tree | Research | Open | before |
| 13 | XC-06 per-window custody; XC-08 spend snapshot; XC-10 custody snapshot | Operator log, `spend-total`, MANIFESTs. The bundle gap of section 5 item 3 | Research verifies. Lead records and pushes | Open | before (snapshots) |
| 14 | **T6 "experiments done" verdict** | Gate items 1-5: 40 of 40 offline recorded, stage 2 and R-1..R-6 status lines, saved records with 0 holdout paths, spend snapshot, custody snapshot | Research sends on a named SHA. The PM relays it | Open (1 of 40 offline recorded) | gate |
| 15 | XC-07, XC-09, XC-11 to XC-15 (provenance, inventory, rulings, pipeline, report, limitations, TR 7.2) | All entries ended | Research, with the lead's runs | Open or partial as in X06 | may follow |
| 16 | **Post-run manuscript fill: P10 (b) and P11-P15** (rev-integration-log-3 "Held for post-run fill") | Fill sheets 6.1, 6.2, 6.4-6.6 and the Slot D/E/H values (XC-14, XC-20) | Research | Open. P10 (b) puts the per-entry "Disclosures (pre-run)" sentences beside the D/E/H values. P11 = L41-L43 (root_head, first-attempt folders and codes; section 3 above has the codes). P12 = L44, L45 (item 42, E48 stored arm). P13 = L46 (binary provenance). P14 = L47 (unfrozen reserve build). P15 = L48, X7 (quiet window intact) | may follow |
| 17 | **Note on docs/lab/paper/v2/reproduction-rules.md:75** | - | Research writes the note. The file is a registered path and is not edited | Open. Line 75 calls f3557d99... a "blob sha256". It is the file sha256 of the LF bytes, and the Git blob is 874881e3 (rev13 corrected at e1a3f60dc; rev-tonight-redteam.md:179; rev-redteam-fix-log-b.md:48). Put a dated correction note in TR T12 or the closeout record, and drop or reword T12's stale `rev13-reproduction-plan.md:90` citation | may follow |
| 18 | XC-19 step W, then XC-17 Linux, then XC-32 macOS | XC-10, XC-12, window closed | Lead or Mac session runs. Research reviews each before the next | Open | may follow |
| 19 | XC-20, XC-21 slot fills; XC-22, XC-23 disclosure lines (including the E15 attempt count, E32 analysis_error, the L43 first-attempt refusals, the quiet-window line) | Steps 15-18 | Research | Open or partial | may follow |
| 20 | **Relay O19 and O20 to the owner** (400 USD study, design rev b questions 1 and 2; study400-readiness.md:148-149) | - | Research drafts. The PM relays and returns the owner's words with the time | Open. O19: when the paid part is funded, and whether amendment 005 (pilot stops on T1e, floor 60) is sealed now; it blocks R22. O20: keep the listening set of up to 40 items, with the engineering lead holding the key | may follow (not X06-blocking) |
| 21 | **Relay XC-28 packet**, including the literature-scope question (xc28-literature-scope-question.md, options 1-3, 1 recommended), the holdout skips (E43, E63, MG-776), the Track C1 ledger gap, parked CUT decisions and reviews.md open items | XC-06 to XC-27 | Research drafts. The owner decides through the PM | Partial (question paste-ready) | may follow |
| 22 | XC-24 to XC-27, XC-29 sign-off, then XC-30 and XC-31 (doc cut) | XC-28 | Research, PM, owner | Open | may follow |

## 7. Summary

- **40 offline entries to run** (42 registered, less E43 and E63, which are not_run with holdout_sealed).
  - 0 have a valid run of record.
  - 1 is recorded not_run: E32, analysis_error, 01:07:50 EST.
  - 1 is held: E04, condition (d), 01:00:27.
  - 0 are running. The driver has been halted since 01:07:50, and the resume was ruled at 08:24.
  - 32 are queued on the non-quiet driver, starting E08, E03, E31, E52, E17, E42.
  - 6 are queued for Sunday's quiet window: E06, E29, E41, E46, E49 and E15 attempt 4 (attempt 3 timed out after
    3 h 16 min under load).
- **"Experiments done" item 1 stands at 1 of 40.** It cannot be met before Sunday, and not until E04 is resolved.
- **Gate item 2 has a custody gap.** E32-r2/bundle.zip (358 MB) is not in MidiGenesis-out, and E15-r3 has no
  summary or bundle.
- **Research steps still open:** 22, listed in order in section 6.
  - 9 sit inside the window or before it: XC-02a/b/c records, T4 (done in substance), K14, the offline resume, T1,
    the quiet window, T5.
  - 5 more must finish before the first Round 8 merge: the MG-1031 sweep, XC-04, XC-05, the snapshots, T6.
  - The rest may follow during MIDI and Round 8.
- **Three steps have no committed definition:** E04's condition (d), the MG-1031 "final secret sweep" brief, and the
  R-1 to R-5 per-block status lines.
