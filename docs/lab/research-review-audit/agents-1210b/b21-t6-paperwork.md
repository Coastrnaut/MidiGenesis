# B21: T6 paperwork, ready to append or send (2026-12-10, research draft)

Doc-only research agent. Written on `research/paper` at 78344a10e. Nothing was built, run, spent, committed or edited
except this file. Sources: `agents-1210b/b13-t6-readiness-tracker.md` (B13, section 5), `rulings-2026-12-10.md` (RUL
§2b, §3b, §4, §5, §19, §20, §24, §26, §37, §38), `rc1-supplement-block-checks.md` (BLK), `x06-research-closeout-
checklist.md` (X06), `agents-1210/a2-xc04-05-reconciliation.md` (A2, adopted by RUL §20.2),
`agents-1210/a4-offline-and-closeout-tracker.md` (A4) and CLAUDE.md's "Freeze transition" paragraph (owner amendment
2026-12-09, ~20:45 EST). Only spend figures, times, status words and hashes already in those files are used. No
adherence, rank, metric or other outcome value is stated.

Blanks are written `____`. Research fills each one from the named source before it appends or sends the text.

## 1. Record lines for BLK (text to append)

Research appends this as a new section at the end of BLK, in one commit. The per-block lines use the BLK section 6
status-line format. One change to that format: spend is given as research **spent** before and after, with the held
reserved amount stated once, because the text spend-totals of stage 1 and stage 2 do not print share reserved (A2
section 1 note).

```
## Record (2026-12-__): XC-02a/b/c, XC-03, XC-08 snapshot, XC-38

Sources: MidiGenesis-out rc1-supp/endcheck-summary.txt at 358c4f95 (sha256
54529eef3bb367976fe022cc034e9fe6096869ad951f65be76abb0b13a246b23); rp031/stage2/room.log end lines; the A2
reconciliation adopted in rulings 2026-12-10 §20.2. Reserved: the research share holds 0.137250 and the ring 0.130600
(ring 0.147432 after R-3 P010) from before stage 1. These are the pre-stage-1 holds of rulings §20.4 and §24, kept by
the no-resend rule. They are the one ruled exception to "reserved 0" in XC-02a, K07 and T4. Nothing else was reserved
at any block end.

### XC-02a, stage 2 close (rulings §20.1, §20.4, §24)

Stage 2 | PASS | ended 2026-12-09 22:18:02 EST (var-a rc 0) | c2 rc 3 P001, P009, P021, P025: plan refused, 0 under ITT (1386e257b) | spent 68.556782 -> 130.396822, delta 61.840040 = wire 61.840040 (§20.2) | reserved: pre-stage-1 holds only (§20.4, §24) | checks read from room.log end lines as ruled in §20.1 | research 2026-12-__ __:__ EST

### XC-02b, fit log before R-1 (rulings §20.3)

Fit log | PASS (T2) | sent 2026-12-09 22:21 EST, cited in rc1-supp/room.log 22:21:17 | S0 130.396822 | R0 = min(370.00, 499.00 - S0) = 368.603178 | CAPS 499.00 | reserve 50.00 | ranks R-1..R-6, none cut (308.20 + 50 = 358.20 <= R0) | allocations as F4 | protocol 943095e2f, blob 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | research 2026-12-__ __:__ EST

### XC-02c, per-block checks R-1..R-6 (rulings §20.1, §20.2; §3b, §4, §2b)

R-1 R1-B2B4 | PASS | 15/15 checks (K01-K15) | spent 130.396822 -> 138.981198 delta 8.584376 = wire 8.584376 | reserved after: pre-stage-1 holds only | cells ____/____/____/____ of 90 | lock free ____ EST | index.csv sha256 ____ | key-1 -> key-2 once at run#127 (P022 s2, HTTP 400 spend_limit, not resent) | research 2026-12-__ __:__ EST
R-2 R2-A-low, R2-A-high-n6, R2-A-high | PASS | 17/17 checks (K01-K15, E1, E2) | spent 138.981198 -> 145.600990 delta 6.619792 = wire 6.619792 | reserved after: pre-stage-1 holds only | cells ____/____/____/____ of 30 + 30 | lock free ____ EST | index.csv sha256 ____ | research 2026-12-__ __:__ EST
R-3 R3-C3-P001..P030 | PASS | 18/18 checks (K01-K15, S1, S2, S3); K07 under amended K07 (15394c207): ring reserved +0.016832 tied to P010's listed 503 | spent 145.600990 -> 162.468310 delta 16.867320 = wire 16.867320 | reserved after: pre-stage-1 holds plus the P010 0.016832 | cells ____/____/____/____ of 30 | lock free ____ EST | index.csv sha256 ____ | research 2026-12-__ __:__ EST
R-4 R4-Clow, R4-Chigh P001..P030 | PASS | 21/21 checks (K01-K15, E1, E2, S1-S4); C-low 11 plan-refused briefs failed under ITT (rulings §4) | spent 162.468310 -> 190.821654 delta 28.353344 = wire 28.353344 | reserved after: as R-3 | cells ____/____/____/____ of 30 + 30 | lock free ____ EST | index.csv sha256 ____ | research 2026-12-__ __:__ EST
R-5 R5-D2 + R5-D2-rank | PASS | 16/16 checks (K01-K15, D1; D1 audited 08:27:51-08:27:54 EST 12-10, rulings §3b) | spent 190.821654 -> 211.016974 delta 20.195320 = wire 20.195320 | reserved after: as R-3 | cells ____/____/____/____ of 300 | lock free ____ EST | index.csv sha256 ____ | open evidence item: D1 binary hash and exact command line from the lead (§20.9 (c)); changes no check | research 2026-12-__ __:__ EST
R-6 R6-C4-P001..P015 | PASS | 18/18 checks (K01-K15, S1, S2, S3; rulings §2b) | spent 211.016974 -> 219.371478 delta 8.354504 = wire 8.354504 | reserved after: as R-3 | cells ____/____/____/____ of 15 | lock free 06:23:04 EST 12-10 (END CLEAN 06:23:07, re-hash 46/46) | index.csv sha256 4d979026____80d7 | research 2026-12-__ __:__ EST

K14 for every block: R-1..R-6 all ended before the quiet window, which is on Sunday after the paid lane's last line
(BLK standing-GO amendment; rulings §37). No block line can fall inside it.

### XC-03, released room and "last evidence line has ended" (rulings §2b, §20.2, §24)

XC-03 | DONE | research's last evidence line, R-6 (R6-C4-P001..P015), ended 2026-12-10 06:23:03 EST | spend-total R6-C4-P015-spend-after.json: research spent 219.371478, reserved 0.137250 (pre-stage-1 holds, §24) | CAPS 499.00 | room released under deviation item 37: 499.00 - 219.371478 - 0.137250 = 279.491272 USD (replaces 279.628522, §2b) | sentinel 499.00 written 08:22:19 EST (room.log:401) | RR (item 45), T1b (item 44), T2 (item 43) and lane O are exploratory, not evidence lines, and reopen no evidence line | research 2026-12-__ __:__ EST

### XC-08 snapshot, evidence spend (rulings §20.2; A2 sections 2-3)

XC-08 snapshot | spend-total at R-6 end, 2026-12-10 06:23:03 EST | research spent 219.371478, reserved 0.137250 | wire-log charged_usd per evidence line: RP-031 stage 1 ____ (spent 59.320934 -> 68.556782, delta 9.235848; wire sum not in A2) | stage 2 61.840040 | R-1 8.584376 | R-2 6.619792 | R-3 16.867320 | R-4 28.353344 | R-5 20.195320 | R-6 8.354504 | R-1..R-6 88.974656 against 308.20 + 50 | delta minus wire 0.000000 on every block and run folder | equal to spend-total: yes (stage 1: ____) | MIDI lane kept apart: engineering share throughout; draws on the released research room start after 08:22:19 EST and are labelled "MIDI lane, owner reallocation of research share 2026-12-09, not evidence" | RR, T1b, T2 and O kept apart | research 2026-12-__ __:__ EST

### XC-38, quiet-window list (rulings §5, §37)

XC-38 | DONE | K14, T1, T5 and section 7.0 step 6 now name the Sunday window with six runs: E06, E29, E41, E46, E49, then E15 attempt 4 | E04 runs in the normal queue (operator.log 08:54:41; rulings §19, §37) | research 2026-12-__ __:__ EST
```

Before appending, research fills:

- the date and time on every line;
- per block, the K05 cell tally, the lock-free time and the full index.csv sha256, from the end-check files listed in
  endcheck-summary.txt (R-6's index hash prefix and suffix are from rulings §2b);
- the RP-031 stage 1 wire sum. A2 checked the stage 1 to stage 2 chain only, not stage 1's own wire logs. Research sums
  `charged_usd` over the stage 1 `wire.jsonl` result events (read-only, rp031/stage1 only) and checks it equals
  9.235848. If it cannot be done before T6, the line says "stage 1 not reconciled" and T6 item 3 names it as open.

## 2. T6 message, pre-filled

Send when every line in the checklist at the end of this section is met. It follows BLK template T6 and adds the
conditions from CLAUDE.md, rulings §37 and deviation item 41.

> From research to the lead, cc PM. Experiments done: {YES | NOT YET, open: item ____} at 2026-12-__ __:__ EST,
> research/paper at ________.
> Research's verdict: its last evidence line has ended. That line was R-6, which ended 2026-12-10 06:23:03 EST
> (XC-03). No further research evidence line will run.
> 1. Recorded: RP-031 stage 2 yes (ended 2026-12-09 22:18:02 EST, PASS, rulings §20.1); R-1..R-6: all six have a status
>    line (BLK record, XC-02c); RC1 offline entries ____ of 40 have a final recorded status (ran: ____; recorded
>    not_run with a cause: ____, including E32 analysis_error and E52 under rulings §38; quiet-window entries recorded
>    under rulings §37: ____ of 6). E43 and E63 stay registered not_run, holdout_sealed (42 in all).
> 2. Records saved to MidiGenesis-out with a sha256 index: every evidence block-end commit and offline record {yes |
>    missing: ____}; MidiGenesis-out commit ________ (final backup after the window, B1). E32-r2/bundle.zip: sha256
>    ________ in the index, file kept outside git at ________. Holdout path check: ____ (any count above 0 is NOT YET).
>    The 15-minute backup was paused for the window and resumed at ____ EST, after T5 (rulings §37).
> 3. Evidence spend snapshot: clean. `spend-total` at R-6 end (06:23:03 EST 12-10): research spent 219.371478,
>    reserved 0.137250 (pre-stage-1 holds, rulings §24). Wire-log sum per evidence line: RP-031 stage 1 ____, stage 2
>    61.840040, R-1 8.584376, R-2 6.619792, R-3 16.867320, R-4 28.353344, R-5 20.195320, R-6 8.354504. Equal to
>    spend-total: {yes | no: ____}. MIDI lane, RR, T1b, T2 and O are kept apart.
> 4. Custody snapshot: clean. Bin-root against cddd8b152: {46 of 46 equal, 0 extra, 0 missing | difference: ____},
>    compare at ____ EST after the window. Every evidence run folder against its MANIFEST or index: {all equal |
>    difference: ____} (stage 1, stage 2, rc1-supp, offline ____ folders).
> 5. This verdict, on the sha above. "Before" items cited: XC-01 (research quiet ____ EST to window closed ____ EST),
>    XC-02a/b/c (BLK record ________), XC-03 (BLK record), XC-04 (merge commit ________), XC-05 (rc 0, log ____ EST,
>    ____ tests), XC-06 (per-window custody incl. the quiet window), XC-08 (snapshot), XC-10 (snapshot):
>    {all met | open: ____}.
> MG-1031 final secret sweep: PASS at ____ EST, rulings §____ (0 matches outside ____ listed placeholders; file counts
> matched by git ls-files).
> No merge, gate or build ran inside the quiet window: {confirmed | broken at ____, disclosed}. The window ran from
> ____ to ____ EST: {all six runs ran | ____ recorded not_run with its cause, not rerun}.
> Round 8 may now merge into main through batch gates, while the MIDI lane runs (CLAUDE.md, Freeze transition,
> 2026-12-09 ~20:45 EST).
> Research listed and hashed files only and read no music outcome.

Checklist before sending (each with its source):

- [ ] W1: the paid lane's last line ended and "lock free" logged (BLK amendment item 2; deviation item 41).
- [ ] W2: the non-quiet driver ended, E26 last (EXP 5.4).
- [ ] XC-01: T1 "research quiet" sent; no research agent, build, token, hash or `find` until "window closed".
- [ ] W3: the six quiet runs ended, or the break is logged. A failed run is recorded not_run with its reason and log
      and counts as recorded; it is not rerun in the window (rulings §37).
- [ ] W4: T5 sent after the lead's "window closed".
- [ ] W5: no merge, gate or build in the window.
- [ ] B1: the lead's final out-repo backup push, "holdout paths 0".
- [ ] T6-2b: the E32-r2/bundle.zip route stated (sha256 in the index, file outside git, place named).
- [ ] S1: MG-1031 sweep PASS (section 4).
- [ ] T6-4a/b, XC-06, XC-10: custody compares done after the window.
- [ ] T6-1c: research checked every offline entry's status file (process fields only).
- [ ] XC-04 and XC-05 done on the current main (section 3).
- [ ] BLK record of section 1 committed, blanks filled.

## 3. XC-04 and XC-05: dry pass, run after the quiet window

Nothing here runs now. Research runs these after T5 and after the lead's final backup push. Every command runs in
`C:/GIT/MidiGenesis/.claude/worktrees/research-paper` only. None of them touches out/ or any holdout path.

### 3.1 XC-04: merge main into research/paper

Inputs: local `main` (the lead confirms no gate is running and no merge is in progress); research/paper with a clean
tree; deviation items 32-46 (and any later item) on main.

Steps:

1. `git status --porcelain` prints nothing. `git log -1 --format='%H %ci' main` is recorded as M.
2. Dry check, no working-tree change: `git merge-tree --write-tree --name-only research/paper main`. Expected: exit 0
   and no "CONFLICT" line. Exit 1 lists the conflicting paths: stop and resolve them by hand in step 3.
3. Real merge: `git merge --no-ff main -m "research/paper: merge main <M short> (XC-04)"`. Resolve any conflict in the
   same step and commit at once. Never leave a merge open while doing anything else.
4. Byte check of the deviation log:
   `git diff --quiet main HEAD -- docs/lab/paper/deviations.md docs/lab/paper/v2/deviation-log.md`. Expected exit 0.
5. List the items after 46 that came in with the merge, for XC-11, XC-20 and XC-22: compare
   `git show <research/paper before merge>:docs/lab/paper/deviations.md` with HEAD's file. Item numbers only.
6. Registration paths: `git diff --name-only <before> HEAD` shows no research-side edit to any of the 23 registration
   paths in `tools/ledger/repath.cpp`. Changes that came from main are expected.

Expected outputs: one merge commit (sha recorded); a deviations diff of 0; a list of new item numbers.

Pass rule: one merge commit, no conflict left, `deviations.md` and `v2/deviation-log.md` byte-equal to main, items
32-46 present. If main moves before T6, repeat steps 1-5 and cite the new merge commit in T6.

### 3.2 XC-05: governance and docs tests on the merged branch

Inputs: the XC-04 merge commit; this worktree's Release tree (`build/windows-msvc/Release`).

Steps:

1. If the merge changed any CMake file or added a governance/docs test, the tree is stale. Research does not build. It
   asks the lead to refresh the tree, or re-runs only `cmake --preset windows-msvc` through the build token. Without a
   current tree, XC-05 is not run.
2. Run through the test token, try mode, below-normal:
   `cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DMODE=try -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8 --timeout 900 --output-log <scratch>/xc05-ctest.log"`
3. Record the rc, the log's modification time and the "tests passed, N tests failed out of M" line.

Expected outputs: rc 0; a log newer than the merge commit; "100% tests passed" with M > 0.

Pass rule: rc 0, every selected test passed, log newer than the merge commit. rc 2 means every token was taken: the
test was **not run**, never a pass. Research retries later and does not report an older log. A failing test is fixed
in a scoped research commit (or sent to the lead if it is not research's file), then XC-04's check and XC-05 run again.

## 4. MG-1031 final secret sweep

Brief: rulings §19. Pass rule: rulings §37. Runs after Sat 2026-12-12 23:59 EST, after T5 and after the lead's final
backup push (B1). Research runs nothing in the quiet window.

Pathspecs (holdout excluded):

- Whole repository: `-- ':(exclude,icase)*holdout*'` (exclude only). On research/paper with Git 2.55.0.windows.3 this
  returned a non-zero count with no holdout-named path in it.
- One folder: `-- ':(icase)docs/lab/' ':(exclude,icase)*holdout*'` (rulings §26 form).
- Do not use a plain folder followed by the exclude (`docs/lab ':(exclude,icase)*holdout*'`). In a test on
  research/paper today it did not apply the exclusion: it returned one more file than the §26 form, and that file was
  holdout-named. Rulings §26 records a different failure of the same form (0 files). Either way it must not be used.

Steps:

1. MidiGenesis-out: check `git -C C:/GIT/MidiGenesis-out rev-parse HEAD` equals `origin/main` and the tracked tree is
   clean. Record the sha as O.
2. Build three lists, each with the whole-repository pathspec above:
   tracked `git ls-files -- <spec>`; untracked `git ls-files --others --exclude-standard -- <spec>`; excluded and
   ignored `git ls-files --others --ignored --exclude-standard -- <spec>` (this includes E32-r2/bundle.zip, kept out by
   `.git/info/exclude`). Print counts only.
3. research/paper `docs/lab`: clean tree, sha recorded as P, list with the §26 folder pathspec.
4. C:/GIT/MidiGenesis-tmp: the script walks it and drops any name matching `holdout` (any case) before descending.
   Independent count: `find C:/GIT/MidiGenesis-tmp -iname '*holdout*' -prune -o -type f -print | wc -l`.
5. Run the research script with `python -I`, read only, over the four lists. Patterns as in rulings §19 (`sk-ant-`
   plus 20 or more key characters; `x-api-key:` with a value; `Authorization: Bearer` with a value;
   `ANTHROPIC_API_KEY=` or `"api_key":` with a non-empty value; the OpenAlex key value matched by sha256 only). Zip
   files are scanned inside. It prints per list: files scanned, matches, placeholder matches, and paths only. It never
   prints, copies or commits a matched value.
6. Guard: for each list, `<list command> | grep -ic holdout` prints 0. Only the number is shown.

Pass rule (all must hold):

- every scanned-file count is above 0;
- each script count equals the independent count of the same pathspec (git ls-files for the three git lists and P;
  `find` for MidiGenesis-tmp);
- the holdout guard count is 0 for every list;
- 0 matches outside known placeholders, which are listed by path and count.

On any match: the path (never the value) goes to the lead, who removes it from history; the owner rotates the key.
On a count mismatch or a 0 count: the sweep is not run. Fix the pathspec and run again.

Output record: a dated section appended to `rulings-2026-12-10.md` (or the day's rulings file), "MG-1031 final
secret sweep", with O and P, the MidiGenesis-tmp time, the four scanned-file counts and their independent counts, the
holdout guard counts, the placeholder list (path and count), the match count, the script's path and sha256, and the
pass or fail. T6 cites that section.

## 5. XC-38 / K14 fix text

Finding: BLK K14 already names the five quiet entries (line 91). The tracker's "still names three" and X06's XC-38
state column ("E46, E41 or E49") are out of date. What K14 still lacks is the Sunday timing and E15 attempt 4. Its
last sentence ("ran in a hand-over gap") describes the order before the owner's "Move it after Sat".

Replacement K14 row for BLK (keep the old text beside it, as BLK does elsewhere):

```
| K14 | Quiet windows | No line of the block, and no dispatch, falls inside the logged quiet window. The window is on Sunday 2026-12-13. It opens after the paid lane's last line has ended (or Sat 2026-12-12 23:59 EST, whichever is later), "lock free" is logged and research's "research quiet" is sent. It holds six runs with nothing else on the machine: the five quiet entries E06, E29, E41, E46 and E49 (E29 confirmed back in by the PM 2026-12-09 after deviation item 42), then E15 attempt 4 (rulings 2026-12-10 §5, §37). A run that fails is recorded not_run with its cause and is not rerun in the window (§37). ~~Earlier (before 2026-12-10): The five quiet entries ran in a hand-over gap with no paid line in flight, after research's "research quiet".~~ |
```

Matching wording notes, appended as "Earlier" lines in the same commit:

- BLK 7.0 step 6: "The quiet window runs on Sunday: E06, E29, E41, E46 and E49, then E15 attempt 4, with nothing else
  on the machine."
- BLK T1: "The window is for the five quiet entries E06, E29, E41, E46 and E49, then E15 attempt 4, ..."
- BLK T5: "{all six quiet-window runs ran | window broken at <hh:mm> by <cause>; disclosed, not rerun}", and "MIDI M0
  may start now" becomes "The MIDI lane continues" (MIDI already runs before the window under the amendment).
- X06 XC-38 row: Step "Quiet window runs are E06, E29, E41, E46 and E49, then E15 attempt 4, on Sunday." State
  "done (K14, T1, T5 and 7.0 step 6 fixed at <sha>)". Earlier list: E41, E46 and E49.
- X06 XC-01 row: add "then E15 attempt 4" after the five entries.

E04 is not in the window (operator.log 08:54:41; rulings §19, §37). A1 and S1 still say 7 runs; the correct number is 6.
