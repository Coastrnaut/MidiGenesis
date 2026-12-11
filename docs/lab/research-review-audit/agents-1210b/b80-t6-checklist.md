# B80: T6 / X06 research checklist in execution order (2026-12-10, about 12:20 EST)

Doc-only research agent. Time from plain `date`: Thu Dec 10 12:17 EST 2026. Written on `research/paper` at
9af7b329b. Nothing was built, run, spent or committed, and no existing file was edited. No holdout path was opened,
listed or searched. Outcome-blind: no result or result_outcome field, no cells.jsonl `status`, no role-result token,
no result or analysis output and no rulings §55 were read. MidiGenesis-out was read for process facts only: the E44
folder names, the last operator.log lines with every line containing "result" dropped, and the HEAD commit.

This file merges and supersedes, for ordering only:

| Short | Source (research/paper unless marked) |
|---|---|
| B21 | agents-1210b/b21-t6-paperwork.md (5caaf871c): record lines, T6 template, XC-04/05 and sweep procedures, K14 text |
| B49 | agents-1210b/b49-t6-status-snapshot.md (3aee0fd16): conditions C1-C20 |
| B53 | agents-1210b/b53-t6-paperwork-drafts.md (77abdce13): C8, C11, C12, C19 drafts |
| B62 | agents-1210b/b62-blk-record.md (1eb1ad657): completed BLK "## Record" section |
| B56 | agents-1210b/b56/README-offline.md (c973e7c97): offline bundle and parts hash check |
| B52 | agents-1210b/b52/README.md (9ac2d4dd8): MG-1031 sweep script |
| B55 | agents-1210b/b55-xc04-dry-merge.md (ee4185e81): XC-04 dry merge |
| RUL | rulings-2026-12-10.md §37 and §56-§71 (§55 not read) |
| X06 | x06-research-closeout-checklist.md (XC ids) |
| BLK | rc1-supplement-block-checks.md (no "## Record" section yet at 9af7b329b) |
| REG | rc1-disclosure-register.md (34f145ae9: items 7-57, open 10) |
| DEV | origin/main `docs/lab/paper/deviations.md` (items 1-49; item 49 at 6e5f2c4da, 12:15 EST) |
| OUT | C:/GIT/MidiGenesis-out, HEAD 2e720b69b (12:12 EST backup, "holdout paths 0") |

Id key: XC-nn = X06 checklist item; C-nn = B49 condition; W-n, B1, S1, T6-n = BLK/B21 window and T6 items; X06-n =
closeout step in this file. Who: R = research, L = lead, PM, O = owner. "Before" = must finish before the first Round 8
merge into main (X06 "Experiments done gate"); "after" = may follow during MIDI and Round 8.

## State at 12:17 EST (process facts only)

- Paid evidence lines: RP-031 stage 2 and R-1..R-6 recorded PASS (RUL §20.1, §65). Nothing in the evidence lane runs
  or is queued.
- Offline entries (40): 6 ran (E02, E03, E08, E17, E31, E42); 3 recorded not_run (E32 analysis_error, E52
  method_not_validated §38, **E44 analysis_error §69**, operator.log 12:03:33 HALT, lead fact 12:11:51); 1 running
  (E51, started 12:11:52); 24 queued in the normal driver (E39 after its primaries, E26 last; E04 in this queue); 6
  queued for the Sunday quiet window (E06, E29, E41, E46, E49, then E15 attempt 4). 6 + 3 + 1 + 24 + 6 = 40. E43 and E63
  stay registered not_run, holdout_sealed (42 in all). **T6 item 1 stands at 9 of 40.**
- E44-r2-analysis has not run: OUT/rc1/offline holds `E44-r2` and `E44-r2.txt` only, no `E44-r2-analysis` folder.
- DEV item 49 (E44 rerun) is on main at 6e5f2c4da. Items 47 and 48 are at d76a827a2 and e0e9ac10b, so the next free
  item number is **50**.

## Phase A: already done (cited by later steps)

| # | Id | What research did | Commit / file | Acceptance met |
|---|---|---|---|---|
| A1 | XC-02a/b/c values | Stage 1, stage 2 and R-1..R-6 status lines with K05 tallies, lock-free times and room.log lines checked | B62 (1eb1ad657); RUL §65 (R-3 = 28 rc 0, 1 failed P017, 1 route failure P010) | every cited time and line number correct (B62 §3.2). **The append to BLK is still open (B2).** |
| A2 | XC-08 (stage 1) | RP-031 stage 1 wire sum 9.235848 = spend delta, 228/228 ok | agents-1210b/b28, 7745e64e4 | delta minus wire 0.000000 |
| A3 | XC-08 sources | Rule: each share from the build that knows it; ~4.20 explained (T2 22 zero-token refusals 4.204130); ~6.40 stays "unreconciled, under review" | RUL §62 (476e44488); §62 addendum (ec61b93f8, final-folder RR billing) | ruling recorded |
| A4 | XC-03 (fact) | R-6 is the last evidence line, ended 06:23:03 EST 12-10; room 279.491272 released under DEV item 37 | RUL §2b, §20.2; text in B62 §2 | the record line lands with B2 |
| A5 | XC-38 (ruling) | Quiet window = six runs (E06, E29, E41, E46, E49, then E15 attempt 4); E04 in the normal queue; a failed window run is not_run and counts | RUL §37 (66fc190a9; updates 5caaf871c, f26e7dc61) | ruled. **The K14 text in BLK is still open (B2).** |
| A6 | C13 / XC-10 (paid half) | Paid-folder hash check: 1,541 of 1,541 listed files present and equal | RUL §59 (ee4185e81), b56 index mode | PASS. M6b, RR and offline folders still open (B12, D3) |
| A7 | C16 / XC-04 (dry) | Dry merge bd650a915 into origin/main 1c5fcbf2a: no conflict; no frozen or registered file differs; no PDF | B55; RUL §59 (ee4185e81) | clean. Repeat at T6 (B8, D6) |
| A8 | S1 (tool) | MG-1031 sweep script written; planted fixtures 11/11 | B52 (9ac2d4dd8); sweep.py sha256 b323e43cf2efa242177cc9dfa27ef146c314fbc4cc0e33c6dfcc5f01a39d4831 | not yet run on a real target (D5) |
| A9 | C13 / XC-10 (tool) | Offline bundle and split-parts check (`--offline`); planted fixtures 8/8 | B56 (c973e7c97) | not yet run on OUT (D3) |
| A10 | T2 scope | T2 closed at the 6 launched blocks (24 of 96 rows); disclosed | RUL §56 (d18586c67); REG item 53 (77abdce13) | done |
| A11 | Disclosures | REG items 55 (b62 glimpse), 56 (silent offline fallback, §70), 57 (E44 not_run + approved rerun); open list 10 | 34f145ae9 | done |
| A12 | §70 | Ruling: truncated-role fallback is a measurement limit for every paid line; per-line counts at T6; fix needed before the 400 USD study (MG-1141) | RUL §70 (6a715d265); b70-r4 names MG-1141 (9af7b329b) | done |
| A13 | E44 | not_run of record (§69, 8f87d42c1); owner "Yes, rerun it (Recommended)" ~12:13 EST (ee18fa352, 74fb36f0c); script read, GO with conditions (§71, 3afde3748); DEV item 49 appended by the lead (main 6e5f2c4da) | as listed | done. The run itself is B6 |
| A14 | Listening tool | New Round 8 id on MG-1045 + MG-1102, hash-pinned round8 build accepted | RUL §67 (bf62f47d6). The id (MG-1140, from the lead) is not yet written in a research file | ruled. Steps 7-9 and 13 wait (E5) |
| A15 | Limitations | b46 revisions 1-2 (40 items) | 34f145ae9 | done |
| A16 | Research ledger | RP-031 next_action: stage 2 and R-1..R-6 recorded | 7748d0451 | done |

## Phase B: before the window (Thu 12-10 to Sat 12-12)

| # | Id | What research does | Exact file or command | Inputs (commit / sha) | Acceptance | Others | State |
|---|---|---|---|---|---|---|---|
| B1 | C8 / T6-2b | Append the item 23 update (bundle route stated) and close open 4 | `rc1-disclosure-register.md`: B53 §1 text under item 23; strike open 4; count line "Open: 9" | OUT 2b0788763 (sha files since 5d4fef48b); bundle.zip sha256 4ff48fcd18fa7f848d90281015cbd48bdaed6e514da0eff852037b9e919e9eef; 4 parts; E52-r2 473bea03…e434 | open 4 closed; nothing else in REG changed; one commit | none | **ready** |
| B2 | C12 + C11 + XC-38 / XC-02a/b/c, XC-03, XC-08 snapshot | Append BLK "## Record" in one commit: B62 §2 text, with three changes: (a) R-3 line per §65 ("28 rc 0 / 1 failed P017 (K02) / 1 route failure P010 (HTTP 503, rc 3, not resent, §20.6) / 0 / 0 of 30"); (b) the XC-08 line from B53 §2, corrected per §62: research and engineering from the frozen 3190b5597 spend-total, reserve from the reserve-build view (23.534042 at T2's END), and "shares minus ring 12.573516: 4.204130 T2 zero-token refusals; about 6.40 unreconciled, under review" (never 0); (c) B21 §5's K14 replacement row and its wording notes (7.0 step 6, T1, T5; A1 and S1 say 6 runs, not 7); then fill every `research 2026-12-__ __:__ EST` | `rc1-supplement-block-checks.md` (new section at the end); X06 rows XC-38 and XC-01 updated in the same commit | B62 sources table (room.log cb8abf0a…b2b2, endcheck-summary 54529eef…6b23, index.csv 4d979026…80d7, R6-C4-P015-spend-after 90f353ce…1361); B53 §2.1 S-now 3db77aa8…2e3e and S-T2 71e4eeb0…c95c | no `____` left; XC-38 reads DONE only with the K14 row in the same commit; no cells.jsonl `status` cited | none | **ready** |
| B3 | C19 | Send DEV run note on item 41's order (B53 §4 text) for the lead to append. **Renumber 47 to 50** (47-49 are taken) | message to the lead via PM; DEV `deviations.md` and `v2/deviation-log.md` on main | DEV at 6e5f2c4da | item 50 on main, byte-equal in both logs; changes no question, unit, measure, test, family or rule | L appends; PM relays | **ready** (send) |
| B4 | C2 | Ask the lead for one operator.log line: E04 runs in the normal queue before E26, not in the window (the 11:30:14 "same HOLD (E29 E04)" wording) | message to the lead | operator.log 08:54:41, 11:30:14 | one unambiguous line logged | L | **ready** (ask) |
| B5 | C9 | Ask the lead to re-copy E-02 into exec2-experiments after its run (11:43:59), commit it, and say whether E08, E42 and E52 write songs | message to the lead | RUL §53; OUT 2b0788763 (exec2 tracked, 12,409 files) | E-02 recopy committed; song question answered | L | **ready** (ask) |
| B6 | E44 rerun (REG open 11; §69, §71) | Before the run: check that DEV item 49 records the new e44-analysis.sh sha256 after the header fix (~12:13 EST, §71). After the run: read rc, elapsed time, output hashes and the start-of-log line (paid lines running, process count) from the log only; confirm builds were held and the driver held at an entry boundary; check `E44-r2-analysis` is new and E44-r2 unchanged | e44-analysis.sh (95cb819c before the fix); DEV item 49 (6e5f2c4da); OUT/rc1/offline/E44-r2-analysis log | frozen mg_evidence 07c1b19096ea26f55bc8de105d2fa806a6dadd5b986edb1a4ab1fecd34691c20; 3b30d4a9b fixtures; 900 s bound | process record complete; a second timeout is recorded as is, with no longer bound; at most one extra run after a missing-fixture error (§71) | L runs (low-load moment, token pools closed, driver held); never in the window | **blocked**: the lead's run (no E44-r2-analysis folder at 12:17) |
| B7 | C10 / T6-1c (part of XC-09) | Check each finished offline entry's status file, process fields only: `status`, `runner_exit`, `reason` (failures), `manifest_sha256`, `selfcheck`. Cut every line before `result`; never print `result_outcome`, cells.jsonl `status` or role-result tokens (§53, §65) | `grep -v -i result OUT/rc1/offline/Exx[-rN].txt` per entry | OUT HEAD at the check | 9 of 9 final now (E02, E03, E08, E17, E31, E42; E32, E52, E44 not_run); add each entry as it ends | none | **ready** (rolling) |
| B8 | C16 / XC-04 (dry) | Re-run the dry merge check | `git merge-tree --write-tree --name-only research/paper main` (in the research-paper worktree) | research/paper HEAD; main HEAD | exit 0, no CONFLICT line | L confirms no gate or merge in progress | **ready** (repeat at D6) |
| B9 | §70 table, prepare | Prepare the per-line table of truncated role answers, one row per line: RP-031 stage 1, stage 2, R-1..R-6, MIDI M*, T1, T1b, T2, RR, O. Columns: line, songs, truncated role answers (process count), source, wording "includes offline fallback parts where roles were truncated". Source column names where the count is logged (lead's process logs; the role-result token on aisong end lines is excluded from briefs until T6, §65). Counts stay blank | new research file (or a section of the T6 report draft) | REG items 10 and 56; RUL §70 | rows and sources named; no count filled | L names the per-line source | **ready** (filling is E1) |
| B10 | C18 | Track the REG open list (now 10; 9 after B1): opens 1, 2, 3, 6 need lead facts; 5 closes after the window; 7 O pre-GO; 9 MG-1129; 10 §70; 11 E44. Decide with the lead whether E52 (§38) and E31 (§42, §49) need a DEV row (B49 §3 item 9) | `rc1-disclosure-register.md` | 34f145ae9 | each open item has an owner and a trigger; not a T6 gate, but T6 cites REG | L facts | **ready** (ongoing) |
| B11 | XC-08 gap (§62) | Keep "about 6.40 unreconciled, under review" in XC-08 until the lead lists it per send; then append the list as an update line | BLK Record, XC-08 line | RUL §62 | stated as unreconciled, never 0; does not block T6 | L lists per send | **blocked**: lead's per-send list (not a T6 blocker) |
| B12 | C13 rest / XC-10 (exploratory folders) | Hash-check M6b and RR folders against their indexes (B56 index mode) once each lane has ended; read RR per §62 (final folder = cell, `-segN-copy` = segments) | `python -I -B agents-1210b/b56/verify_index_hashes.py C:/GIT/MidiGenesis-out` scoped to the lane | OUT HEAD after the lane's last backup | all listed files present and equal | L reports lane end | **blocked**: M6b and RR still running |
| B13 | E15 attempt 4 risk | Ask the lead to confirm E15's bundle step handles zip64 or splits before Sunday (E15-r3.txt "would need zip64") | message to the lead | B49 §5 | lead's yes logged before the window | L | **ready** (ask) |
| B14 | C1 / W2 | Watch the normal driver: E51 running, then 24 queued (E04 in the queue, E39 after its primaries, E26 last); held at an entry boundary during the E44-r2 rerun | operator.log process lines (`grep -v -i result`) | OUT HEAD | 34 of 34 non-quiet entries final before the window | L runs | **blocked**: driver in progress |

## Phase C: the quiet window (Sun 12-13; research runs nothing)

| # | Id | What research does | File / command | Inputs | Acceptance | Others | State |
|---|---|---|---|---|---|---|---|
| C1 | W1 | Confirm the paid lane's last line ended and "lock free" is logged; RR, T1b, T2, O and MIDI all ended (no send after Sat 22:30 EST) | room/run logs, process lines | OUT HEAD | lock free logged | L | **blocked**: Sat 12-12 23:59 EST |
| C2 | W2 | Confirm the non-quiet driver ended with E26 | operator.log | - | E26 end line | L | **blocked**: B14 |
| C3 | XC-01 | Send "research quiet" with the EST time; stop every research agent; no hash, `find`, ctest or token until "window closed" | message to the lead and PM (BLK T1) | - | sent before the first quiet run | PM relays | **blocked**: quiet window |
| C4 | W3 | (Lead) runs E06, E29, E41, E46, E49, then E15 attempt 4 with nothing else on the machine; a failure is recorded not_run with its reason and log, counts as recorded, and is not rerun (§37) | operator.log | frozen bin-root cddd8b152 | six runs ended, or the break logged | L | **blocked**: quiet window |
| C5 | W4, W5 | Send T5 after the lead's "window closed"; confirm no merge, gate or build inside the window; the 15-minute backup resumes after T5 | BLK T5 (B21 §5 wording) | - | T5 sent; W5 confirmed or the break disclosed | L, PM | **blocked**: quiet window |

## Phase D: after the window, up to T6 (all "before" the Round 8 merge)

| # | Id | What research does | Exact file or command | Inputs | Acceptance | Others | State |
|---|---|---|---|---|---|---|---|
| D1 | B1 / C7 | Check the lead's final out-repo backup: every offline folder, bundle sidecar and parts list tracked; "holdout paths 0"; HEAD = origin/main; record the sha as O | `git -C C:/GIT/MidiGenesis-out rev-parse HEAD origin/main`; `git -C … status --porcelain` | the lead's push | O recorded; clean tree | L pushes | **blocked**: window end (C5) |
| D2 | C14 / XC-06, T6-4a | Verify the bin-root compare covering the window: 46 of 46 equal, 0 extra, 0 missing against cddd8b152 | lead's compare record (operator log) | manifest cddd8b152 | one compare after the window, equal | L records, R verifies | **blocked**: C5 |
| D3 | C13 / XC-10, T6-4b | Hash every offline folder: bundles, split parts, sidecars, run manifests | `cmd //c "start /belownormal /wait /b python -I -B C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/research-review-audit/agents-1210b/b56/verify_index_hashes.py C:/GIT/MidiGenesis-out --offline"` | O (D1); B56 c973e7c97 | exit 0, 0 fault rows; `info` rows for repo-relative songs folders are expected; `skipped_blocked` count only | none | **blocked**: D1 |
| D4 | C10 / T6-1c | Finish the status-file check for the remaining entries, including the six quiet ones, process fields only (as B7) | as B7 | O | 40 of 40 have a final process status; E43, E63 not_run holdout_sealed | none | **blocked**: C4, D1 |
| D5 | S1 / MG-1031 | Run the final secret sweep: shell counts first, then sweep.py on OUT (tracked, untracked, ignored), research/paper `docs/lab/`, and C:/GIT/MidiGenesis-tmp, with `--require-clean`, `--expect`, `--key-sha256 <openalex sha256>` and the placeholder list. Record a dated "MG-1031 final secret sweep" section in the day's rulings file | B52 §"Usage for the S1 run" (exact commands); output to a file outside the targets | O; research/paper P; sweep.py b323e43c…4831 | exit 0: every list scanned with a count above 0, scanned = independent = `--expect` count, guard 0, 0 matches outside placeholders. Exit 2 = not run; exit 3 = paths (never values) to the lead, owner rotates the key | L removes any hit; O rotates | **blocked**: D1 (after Sat 23:59, after T5) |
| D6 | C16 / XC-04 | Real merge of main into research/paper; byte check of `deviations.md` and `v2/deviation-log.md`; list items after 46 (expect 47-50 at least) for XC-11, XC-20, XC-22; check none of the 23 repath.cpp registration paths edited on the research side; keep research's CLAUDE.md "Steering through the PM" line, wrap it at ~120 columns in a CLAUDE.md-only commit (B55 resolution 2) | B21 §3.1 steps 1-6 (`git merge-tree …`, then `git merge --no-ff main -m "research/paper: merge main <M> (XC-04)"`, then `git diff --quiet main HEAD -- docs/lab/paper/deviations.md docs/lab/paper/v2/deviation-log.md`) | main M at the time; research/paper HEAD | one merge commit, no conflict left, deviation logs byte-equal (exit 0) | L confirms no gate or merge in progress | **blocked**: after the runs (C5); dry check B8 is ready |
| D7 | regeneration | Regenerate the paper registers offline on the merged branch, as at 5c60d73b0, and commit only if bytes change | `python -I docs/lab/paper/tools/integrate.py`; `python -I docs/lab/paper/tools/build_sources.py --offline` | D6 merge commit | 0 network requests; outputs committed or unchanged; flat docs/lab/pdf rule kept | none | **blocked**: D6 |
| D8 | XC-05 | Governance and docs tests on the merged branch through the test token, try mode, below-normal. If the merge changed a CMake file or added a gov/docs test, ask the lead to refresh the Release tree first (research does not build) | `cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DMODE=try -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8 --timeout 900 --output-log <scratch>/xc05-ctest.log"` | D6/D7 commit; current Release tree | rc 0, 100% passed with M > 0, log newer than the merge commit. rc 2 = not run (token refused), never a pass | L refreshes the tree if stale | **blocked**: D6, D7, after the runs |
| D9 | T6 | Send the T6 verdict on a named research/paper sha (B21 §2 template) with these updates: item 1 lists E44 as recorded not_run (analysis_error, §69) beside E32 and E52, and states "E44-r2-analysis (DEV item 49): {ran rc __ at __ EST, reported beside the not_run at X06 \| not yet run}"; quiet window "six runs"; item 3 states the §62 gap as "about 6.40 unreconciled, under review"; add "per-line truncated-role counts (§70) are reported beside each paid line's result at X06 (E1)"; cite B1 (REG), B2 (BLK Record), D3, D5 (rulings section), D6 (merge sha), D8 (rc 0, log time, test count) | message to the lead, cc PM | all of B1, B2, B3, C1-C5, D1-D8 | every B21 §2 checklist line ticked with its source; "Experiments done: YES" only then | PM relays; L starts Round 8 batch gates | **blocked**: D1-D8 |

## Phase E: after T6 (X06 items; "after", during MIDI and Round 8)

| # | Id | What research does | File / command | Inputs | Acceptance | Others | State |
|---|---|---|---|---|---|---|---|
| E1 | §70 counts (XC-13, XC-14) | Fill B9's table: truncated role answers per paid line as a process field beside each result, with the fixed wording; no result reclassified. RC1 has no per-song flag, so the count is per line (REG item 10: 39 in RC1). MG-1141 (per-role truncated-fallback count in result.json plus an "all roles model-written" flag) is required before the 400 USD study, not for RC1 | B9 table; T6-released run records | lead's per-line source | every paid line has a count or "unknown, source missing" | L supplies counts | **blocked**: T6 release; MG-1141 only for the 400 USD study |
| E2 | E44 report (REG open 11) | Report the E44-r2-analysis outcome in its own line beside the frozen not_run, never in its place; E44 is a census entry, no Holm term changes | X06 XC-13/XC-14 text; REG item 57 update | B6 process record; DEV item 49 | reported beside, labelled analysis-only rerun on recorded calls; REG open 11 closed | L | **blocked**: B6 run, then T6 release |
| E3 | E31 outcome check (§68.3) | Check E31's recorded outcome against the declared not_estimable record | E31 result files, opened only after T6 | T6 | record matches or a disclosed note | none | **blocked**: T6 |
| E4 | XC-07 | C2 provenance line by line (model ids, effort, timeout; offline argv and order) | paid result.json and wire logs; offline plan listings | T6 release | every line matches | none | **blocked**: T6 |
| E5 | Listening packet (§66, §67) | Runbook steps 1-6 may run now; steps 7-9 and 13 wait for the tool; draw_codes.py cross-checks `mapping_sha256`; the packet manifest names branch, commit and bin-manifest sha256, labelled "exploratory listening; round8 build, not main" | agents-1210b/b64 runbook; b5 Rev 3 | the new id (MG-1140, lead) on round8 with its own tests passing; binaries copied out with a bin-manifest | key and mapping_sha256 reproduced; BS.1770-5 within 0.1 LU | L builds the id; O listens | **blocked**: MG-1140 tool (steps 1-6 ready) |
| E6 | XC-09 | Run inventory per entry, paid cell and block (incl. E43, E63, E32 part 2, E31, E44, E52) | X06 XC-09 | D4; B62 K05 tallies; T6 | every count sums to the planned total | none | **blocked**: T6 |
| E7 | XC-11 | Deviation and ruling review: items 32-50 and any later; each ruling's commit time before its first affected call | DEV on the D6 merge; RUL | D6 | every item checked | none | **blocked**: D6, T6 |
| E8 | XC-12 | Closeout pipeline: MG-820 claim table (Holm once per family; family value per entry and m = 17 only round-level, §60; not_run members p = 1, incl. E32 per §68.1), MG-821, 823, 824, 826, 827 | X06 XC-12 | all 40 entries ended; D2; D3 | each step has a run folder, manifest and pass/fail | L runs the pipeline | **blocked**: T6 |
| E9 | XC-13 | RP-031, stage 2 and supplement report: 0 USD offline steps first, then RPT 1-17 and T1-T8; supplement blocks descriptive only; include E1's §70 column | X06 XC-13 | XC-07 to XC-11 | every RPT step filled | none | **blocked**: T6, E1, E4, E6, E7 |
| E10 | XC-14, XC-15 | Limitations and fill sheets for all 42 entries (b46 revisions, §70 limit, §69, §56); TR 7.2 17 contrasts with Holm per §60 | X06 XC-14, XC-15; rev11 fill sheets (a28530de0) | E8, E9 | 42 of 42 and 17 rows filled from verified files | none | **blocked**: E8, E9 |
| E11 | XC-20 to XC-23 | Slot fills A-J, slot I, Table 11 rows (items to 50+), run-condition disclosure lines (quiet window six runs; broken window disclosed, never rerun) | X06 XC-20..XC-23 | E6-E10; D6 | each slot points to a verified source | none | **blocked**: E6-E10 |
| E12 | XC-24, XC-25 | Candidate-study costs per cell; REV-17 rerun on the filled text | X06 | E9, E11 | no open blocker or major | none | **blocked**: E11 (XC-24 partial at 254e1ea0c, cabef1cf8) |
| E13 | XC-19, XC-17, XC-32 | Reproduction: Windows step W, then Linux WSL2 Track A, then macOS A-ind, on 3190b5597 and the stored outputs only | X06 | frozen bin-root; D3 | each leg reproduced or labelled "not reproduced" with its reason | L builds Linux/macOS | **blocked**: T6 (stored outputs final) |
| E14 | XC-26 to XC-31, XC-33 to XC-37 | Doc-cut decisions, locator SHAs, the cut (fold agents-1210b notes after T6, never before: B55 resolution 3), DOC-V11, spec-folder rule, doc-count recheck, 11 corpus entries (DEV 42), exec-root disclosures | X06 G section | O decisions via PM | each item met or disposed | PM, O | **blocked**: T6 (XC-27 partial at c758d0b28, 2fe6e2583) |
| E15 | XC-28 | Owner disposition packet: unresolved attempts, costs, eligibility, holdout skips (E43, E63, MG-776), Track C1 ledger gap, parked CUT items, open REG items | X06 XC-28 | XC-06 to XC-27 | each item has the owner's disposition with its time | PM relays, O | **blocked**: E6-E14 |
| E16 | X06-1 / XC-29 | Closeout record and sign-off: research verdict (REV-11, REV-06, REV-14 done; XC-01..XC-28 and XC-32 met or disposed); PM verdict separately; owner signs X06 | X06 README "RC1 closeout record" | E15 | separate research and PM verdicts; owner signature | PM, O | **blocked**: E15 |

## Counts

| State | n | Steps |
|---|---|---|
| Done | 16 | A1-A16 |
| Ready now | 10 | B1, B2, B3, B4, B5, B7, B8, B9, B10, B13 (E5's runbook steps 1-6 can also run, but the row is counted as blocked) |
| Blocked | 34 | B6, B11, B12, B14 (4); C1-C5 (5); D1-D9 (9); E1-E16 (16) |

Total 60 steps. Of the 34 blocked, 15 (B14, C1-C5, D1-D9) stand between now and T6 YES. B6 (E44 rerun), B11 (§62 gap)
and B12 (exploratory M6b/RR folders) do not hold T6: the T6 message states their state as it is. E1-E16 follow T6.

Blockers and the steps they hold:

| Blocker | Steps held |
|---|---|
| E44-r2 run (lead, low-load moment, builds held, driver at an entry boundary) | B6, then E2 |
| Normal offline driver (E51 running, 24 queued, E26 last) | B14, C2 |
| Paid lane end, Sat 12-12 23:59 EST | C1 |
| Quiet window (Sun 12-13, six runs) | C3, C4, C5, then D1-D9 |
| §62 gap (~6.40, lead's per-send list) | B11 (not a T6 blocker) |
| M6b and RR lanes still running | B12 |
| MG-1141 (per-role truncated-fallback count) | 400 USD study only; RC1's §70 counts (E1) wait for T6, not for MG-1141 |
| Listening tool (MG-1140, round8 build) | E5 steps 7-9 and 13 |
| Regeneration and gov/docs ctest through the token, after the runs | D7, D8 |
| T6 release of result files | E1-E4, E6-E16 |

Earliest T6 YES is unchanged from B49: Sun 12-13 about 08:00 EST if the window opens at Sat 23:59 and takes about 5 h;
likely 11:00-15:00 EST. Doing B1-B10 and B13 before Saturday leaves only D1-D9 for Sunday.
