# 13.R4 research input: research transition and expanded steering

Research lead, research/paper, 2026-12-10 (drafted 12:05-12:15 EST). Written for the PM's owner brief of 12:03 EST.
Outcome-blind: no RC1 registered-entry outcome is stated. Post-RC1 lines are cited by rulings number only. Built from
b40, b19, b15, b16, b29, b42, b46, b47 rev 2, b54 and b60, which are reused rather than redone. The part files are in
agents-1210b/b70/; this file is their single assembled copy. Revised after the b74 critique (change log
`b84-b70-fix-log.md`).

**Rulings read.** `rulings-2026-12-10.md` §1-§71 @ 531a64398, with §55 not read. Part 1 read §1-§65 @ ec61b93f8, part 2
§1-§64 @ bf62f47d6 and part 3 §1-§63 @ ec61b93f8; this revision adds §4, §66-§71.

**Relation to b75.** `b75-study400-design-v3.md` (9af7b329b) is the detailed design draft that follows part 4. Part 4
is research's position, and v3 is corrected to it where they differ, unless the lead rules otherwise after the b82 red
team of v3, which is pending. The planned v4 is `b87-study400-design-v4.md`; the 13.R6 input is
`b85-r6-research-input.md`.

**Glossary.**
- **RC1**: the first frozen build (MG-769) and its exploratory runs: 42 registered offline entries (40 in the T6 count; E43 and E63
  sealed outside it) and the paid evidence lines (RP-031 stages 1-2, R-1..R-6).
- **T6**: research's written "experiments done" verdict on a named SHA. **X06**: research's closeout checklist; its five
  items must hold before Round 8 merges into main.
- **Quiet window**: a run window with nothing else on the machine, for E06, E29, E41, E46, E49 and E15 attempt 4.
- **not_run**: a recorded disposition for an entry that did not produce its registered analysis. It is reported, and
  no effect is estimated from it.
- **Arms of the 400 USD study**: **T** = the arm with typed song tools; **P+** = the plan-only baseline allowed the same
  revisions; **P** = plain plan-only (one call), now only a 0 USD local side table.
- **Q1-Q10**: the ten components of the binary "qualified complete song" endpoint (part 4 §5).
- **40/300/60**: pilot / evaluation / protected contingency, in USD.
- **T1..T11** are the target topic files (part 5); **T01..T26** are the crosswalk topics (part 3); **T1, T1b, T2** are
  post-RC1 exploratory lines (part 2 §4).
- **R19-NN**: the 40 tasks of 13.R3; **D1-D10**: research's open points with 13.R3 (part 11); **XC-nn**: X06 check rows.
- **MG-1133** (FS-B): fixed tool subset, turn bound and brief inputs; **FS-D** (unallocated): strict removal of
  `metrics_catalog` and `evaluate_*`.

## Research summary (one page)

1. **State.** 9 of 40 offline entries are final (6 ran; E32, E52 and E44 not_run of record; b80). The offline driver
   halted at 12:03:33 on E44 for the lead's review. E44 is now a not_run of record (runner timeout under load, rulings
   §69). An analysis-only rerun on the recorded calls is approved (owner ~12:13 EST, §69; GO, §71) and runs at the
   driver's E13 boundary with builds held, beside the not_run and never in its place. T6 is no earlier than Sun 12-13
   about 08:00 EST, and more likely 11:00-15:00. It slips if the normal driver has not finished by Sat 23:59. Closeout
   items that need no released outcome start now (part 1); outcome-dependent items wait for T6.
2. **Reuse (owner A/B/C/D).** 62 rows; 11 final: A 1, B 1, C 2, D 7. 49 provisional, 2 not classed. Classes rest on
   design, process and provenance, never on direction. Paid-line A (prov.) classes carry the MG-1141 silent-fallback
   limit (rulings §70). Two possible later methods papers are named; none is started.
3. **Crosswalk.** All 26 topics. The MG and acceptance columns are filled from the lead's values (12-10), with the
   lead's corrections. Only native repair and structure lack an owner at topic level. The T02 silent fallback is
   MG-1141 and the T24 vacuous pass is MG-1142, which includes `governance.daw_ableton_reports` (b81 @ 375d33afd).
   Other sub-requirement gaps are listed in part 3.
4. **400 USD verdict.** The owner's question (independently qualified complete songs under equal maximum resources)
   is the stronger question and should govern. b47 rev 2 answers a narrower one (first-attempt window acceptance),
   so the sections listed in part 4 §11 are replaced, not patched. Code facts at 3190b5597 block the design as
   written:
   - `--rich-tools no` gives arm T only the evaluate_* tools;
   - the 23-tool subset breaks the 16-per-role and 20-per-request caps.
   - **Recommendation:** two arms, T vs a strong plan-only P+ with 19 matched resources; a binary 10-component
     endpoint with independent checks; every attempt and turn counted; funding 40/300/60. The fixed tool subset needs
     MG-1133 (FS-B) plus the unallocated FS-D.
   - **Realistic n:** about 70-130 pairs. Only differences of about 0.15-0.20 are likely to be resolved; say so before
     the run. No "MCP" wording before MG-1135 passes.
   - **Not yet agreed:** dropping arm P against 13.R4 item 3 (D9), and 2 repairs against 13.R3's "at most one" (D10).
   - Part 4 has not yet had an independent red team (L8, owed before 13.R5 sign-off); b82 on v3 is pending. The power
     table is unverified until L4 (b88) recomputes it.
5. **R19-01..40.** Existing RP 1, extend 9, new 1 (no id), done 8, superseded 1, duplicate 8, blocked on evidence 7,
   blocked on engineering 1, blocked on owner 4. Ten can run now at 0 USD (06 waits in part on the lead).
6. **Agents.** 8 lanes A1-A8 with pinned inputs and owned outputs (part 1 §6). L3 and L8 now work on part 4 and v3;
   the L4 and L5 outputs are b88 and b89. With 6 agents, L3+L4 and L6+L7 merge; L8 (criticism) stays independent.
7. **Listening.** Owner-only, descriptive, outside the primary. The packet tool is MG-1140 (allocated), on MG-1045 and
   the MG-294/MG-284 render path (rulings §66, §67 as corrected at 531a64398). A hash-pinned round8 build is accepted.
8. **Ledger.** Option C is recommended. The compact Spec Kit pilot needs an owner amendment; research does not ask
   for one.
9. **Docs/G10.** Research accepts the compromise for its files. It counters only a new `r19-work/` folder: R19
   outputs consolidate into the 19 files, with 24 files while the 400 USD study runs.
10. **Q1-Q8** are refreshed in part 1 §10. **Part 11:** D1-D4 are aligned with part 4 (D1 and D4 agreed; D3 agreed on
    funding and n; D2 revised). D5-D7, D9 and D10 stay open. D8 is dropped because the owner settled the
    six-exchange cadence. There are nine questions for 13.R5.
11. **Limitations and not-run.** E31 D, a material deviation (rulings §42, §46, §49); E32 not_run, analysis_error (§25);
    E52 not_run, method_not_validated (§38); E44 not_run, analysis_error (§69); E43 and E63 not_run, sealed (OD-R8-1);
    M5a refused at dry run, nothing sent (§27); T2 closed at 6 of 24 blocks (§56); E15's 3 failed attempts (§5); the
    6.40 USD unreconciled share-ring residue (§62); the MG-1141 silent offline fallback after truncated role answers
    (§70). Limitations are b46's 30 items plus MG-1141. Nothing here is reported as a result.

**Revision 12-10 ~12:12 EST (PM review):** part 4 is research's position. Part 1 Q3/Q4, part 11 D1-D4 and the
questions, and R19-06 were revised to match it. D8 was dropped.

**Revision b84 (12-10, after the b74 critique):** part 1 §6 lanes re-pointed to part 4 and v3; part 5 R19 rows and
counts revised to part 4; MG-1140, MG-1141 and MG-1142 named; E44 recorded as not_run of record; D9 and D10 added;
pins, glossary and limitations line added.

---

<!-- part-1-6-10.md -->
# B70 part 1, 6, 10: closeout state and plan, agent lanes, 13.R3 Q1-Q8 refreshed

Doc-only research agent, Thu 2026-12-10, written 12:07-12:40 EST (plain `date`). Draft for the research lead, for the
PM's six-round steering (owner brief relayed 12:03 EST). It allocates, registers, seals, spends and edits nothing.

**Outcome-blind.** No RC1 registered-entry outcome is stated or was read. No `result`, `result_outcome`, `result.json`,
`result.md`, cells.jsonl `status` or role-result token was read. Post-RC1 exploratory lines are cited by rulings number
only. Operator-log lines were read with outcome fields masked.

## 0. Pins

| Key | What | Pin |
|---|---|---|
| STEER | `docs/lab/engineering/steer.md` §13.R3 (ChatGPT) and §13.R4 (agreed direction, draft) | origin/round8/integ c75cc899b |
| MAIN | origin/main | d76a827a2 |
| RP | research/paper HEAD at writing (all research files below unless a commit is given) | eb3e521dd |
| B29 | research's 13.R3 response (`agents-1210b/b29-13r3-research-response.md`) | fed116b43 (as placed in STEER) |
| RUL | `rulings-2026-12-10.md` §1-§65 (§55 not read) | ec61b93f8 |
| B49 | T6 status snapshot, 11:49 EST | RP |
| B13 / B21 / B53 | T6 tracker / T6 paperwork / paperwork drafts | 66fc190a9 / 5caaf871c / 77abdce13 |
| X06 | `x06-research-closeout-checklist.md` | 26a7b404f |
| BLK | `rc1-supplement-block-checks.md` | 8e6d52316 |
| REG | `rc1-disclosure-register.md` ("Still open", about 12:05 EST) | 77abdce13 |
| B42 / B46 / B60 | owner packet / limitations / discussion | 0bde4ae8d / d4f159ca3 / 2203c322b |
| B44 / B51 | manuscript patch queue / results skeleton | c34ad0cd4 |
| B47 / B54 | 400 USD preregistration draft rev 2 / its red team | eb3e521dd / 9dd0556c9 |
| OPLOG | `C:/GIT/MidiGenesis-out/rc1/offline/operator.log` (file time 12:03) | read 12:05 EST, outcome fields masked |
| RUL+ | `rulings-2026-12-10.md` §66-§71 (b84 revision: E44 §69, §71; silent fallback §70; §67 correction) | 531a64398 |
| B80 / B81 | merged T6/X06 checklist / MG-1141 and MG-1142 research acceptance | dba6bbd4c / 375d33afd |
| B75 | 400 USD design v3 draft (follows part 4) | 9af7b329b |

## 1. State and closeout plan

### 1.1 What research can review now, and what it cannot

"Released" below means research may read and use it under the rulings. The owner said new evidence is ready. The PM
should name the exact summaries meant. Until then research treats the first table as the released set.

**Released and reviewable now**

| Evidence | What research may use | Source |
|---|---|---|
| Process records of the offline driver | status, runner exit, manifest sha256, selfcheck, start and end times. Never `result*` fields | OPLOG; B49 §2; RUL §53, §65 |
| E32 | three rows: frozen not_run (analysis_error); corrected-build re-analysis; planned exploratory rerun after MG-1111 | RUL §25, §29; STEER 13.0b |
| E52-r2 | registered not_run (method_not_validated) stands; no rerun or re-analysis inside RC1 | RUL §38; OPLOG 11:32:37 |
| E43, E63 | registered not_run, sealed, outside the 40 | B49 §2.2 |
| Paid evidence lines | RP-031 stage 2 and R-1..R-6 are recorded, with block-end process tallies | RUL §20.1, §65; B49 §2.1; b62 |
| Spend snapshot | values exist for XC-08; about 6.40 USD is "unreconciled, under review", never zero | B21 §1; RUL §62 |
| Method rulings | method 10 settled; Holm per family plus m = 17 only round-level | RUL §36, §40, §60 |
| Post-RC1 exploratory lines | T1 re-report; T2 | RUL §36 item 3; RUL §55, §56 (by number only) |

**Restricted, incomplete or awaiting release**

| Evidence | State at 12:05 EST | Waits on |
|---|---|---|
| 6 offline entries that ran (E02, E03, E08, E17, E31, E42) | outcome fields exist; research has not read them | T6, then XC-09/XC-12 verification. Two agent glimpses are disclosed and unused (RUL §53, §65) |
| E44 | not_run of record (runner exit 7, analysis_error: `entry analyze` hit the 900 s bound under load; RUL §69). The analysis-only rerun E44-r2-analysis is approved (owner ~12:13 EST, §69; script GO, §71) and has not run (b80 B6) | the driver's E13 boundary, with builds held and the driver held (§71 addendum); reported beside the not_run, never in its place |
| 25 normal entries not yet final (E51 running at b80's check, 24 queued; E04 included, E39 after its primaries, E26 last) | not run | the normal driver (running again after the E44 halt) |
| 6 quiet-window entries (E06, E29, E41, E46, E49, then E15 attempt 4) | not run | the window after the paid lane, not before Sat 12-12 23:59 EST |
| RPT steps and supplement report (XC-13) | not started | after the window |
| Running exploratory lanes: RR-1, T1b L2, plan16k M6a/M6b, O, MIDI | not T6 items; must end before the window | lane ends; Sat 22:30 last start |
| Reproduction legs W, WSL, macOS (XC-19, XC-17, XC-32) | not started | after the window; lead builds; research reads receipts |

Offline count (T6 item 1): **9 of 40 final** (6 ran; E32, E52 and E44 not_run of record; B80 A13, B7), 25 not yet
final in the normal driver, 6 in the quiet window. Earliest T6 YES stays about Sun 12-13 08:00 EST; 11:00-15:00 EST is
likelier (B13 §4, B49 §4). The E44 halt (12:03:33) and the driver hold at E13 for E44-r2-analysis can push the normal
driver's end later. If the normal driver has not ended by Sat 23:59, the window waits.

### 1.2 T6/X06 prerequisites

T6 is research's written "experiments done" verdict. It lets Round 8 merge into main (CLAUDE.md, freeze transition).

**X06 "experiments done" items (all five before main changes):**
1. Stage 2, R-1..R-6 and all 40 offline entries recorded.
2. Every block-end commit and offline record in MidiGenesis-out with its sha256 index; the excluded-path check is 0.
3. Evidence spend snapshot: `spend-total` plus the wire-log sum per evidence line.
4. Bin-root snapshot against cddd8b152 (46/46), and every evidence run folder against its MANIFEST.
5. Research's written verdict on a named research/paper SHA (template T6 in BLK).

**"Before" rows T6 cites:** XC-01 (research quiet at window start), XC-02a/b/c, XC-03, XC-04 (merge main into
research/paper), XC-05 (governance/docs ctest through the test token), XC-06, the XC-08 snapshot, the XC-10 snapshot,
XC-38 (quiet-window list fixed everywhere).

**Other conditions (B49 C1-C20, refreshed):**

| # | Condition | Owner | Now |
|---|---|---|---|
| C1 | Normal driver ends (E26 last) | lead | halted at E44 12:03:33, running again; E44 not_run of record (§69); E51 running, 24 queued (B80 B14); held at E13 during E44-r2-analysis (§71) |
| C2 | E04 placement logged in one line | lead | open |
| C3 | Paid lane ends, "lock free" logged | lead | lanes running |
| C4-C6 | XC-01 quiet; the window; T5 "window closed" | research, lead, PM | not started (Sun) |
| C7 | Final out-repo backup after the window | lead | 15-minute backups running |
| C8 | Bundle route note for E32-r2 (and E52-r2); close REG open 4 | research | lead side done |
| C9 | exec2-experiments tracked; E-02 recopied | lead | open |
| C10 | T6-1c: research checks every offline status file (process fields only, never `result_outcome`); XC-09 | research | ready, rolling (B80 B7): 9 final statuses to check now; the 6 quiet ones after C6 |
| C11 | XC-08 snapshot committed | research | values exist; 6.40 open (RUL §62) |
| C12 | XC-02a/b/c, XC-03, XC-38 record in BLK | research | b62 tallies ruled (RUL §65); not appended |
| C13 | Hash paid folders now; offline folders after C7 | research | b56 tool ready (planted 8/8), not run on the out-repo |
| C14 | Bin-root compare covering the window | lead, research | after the window |
| C15 | Final secret sweep, non-zero scanned count equal to an independent count | research | no sweep script yet |
| C16, C17 | XC-04 merge; XC-05 tests | research | b55 dry merge done; real one after the window |
| C18 | REG open items 1-7, 9 | research, lead facts | 8 open (REG "Still open") |
| C19 | Deviation item 41 run note | research | open |
| C20 | T6 sent on a named SHA | research, PM | after C1-C17 |

New since B49: the E44 halt (C1), now resolved as not_run of record (RUL §69), with an approved analysis-only rerun
at the driver's E13 boundary (§71 addendum). The rerun's hold on the driver is on the critical path.

### 1.3 The owner's closeout items 1-10

Lane numbers refer to section 6. "Now" means it can start at 0 USD today, outcome-blind. "Waits" names the blocker.

| # | Item | Starts now | Waits | Lane / agent | Output, then destination |
|---|---|---|---|---|---|
| 1 | Registered analyses completion | Inventory of all 42 entries, 7 paid lines and post-RC1 lanes from process fields; E32 three rows; E52 and other settled not_run rows | Final status of 31 entries (25 in the normal driver, 6 in the window); the E44-r2-analysis record; XC-09/XC-12 after all entries end; research verification after T6 | L1 / A1 | b71, then T1 `paper/README.md` closeout record and X06 |
| 2 | Independent verification | Hash check of paid folders (C13) with the b56 tool; write and test the secret-sweep script on planted fixtures (C15); recomputation plan for Step W | Offline hashes after C7; recomputation of numbers after T6 (XC-19); WSL and macOS legs after lead builds (XC-17, XC-32) | L1 / A1 (hashes), L8 / A8 (independent re-trace) | b71 hash section; b78; then T3 `technical-report.md` |
| 3 | Result tables | Table shells and rules are done (b51, RUL §60); add the paid-line and post-RC1 shells | Every number: only from verified files after T6 (b44 Block 5) | L2 / A2 | b72, then T2 and T3 |
| 4 | Manuscript | b44 Blocks 1-4 and 6 (wording, deviation rows, Holm text); Section 6.4 home for post-RC1 lines; b60 discussion frame | Block 5 fills after T6; lead applies every patch serially | L2 / A2 with L5 / A5 | b72 patch list, then T2 `manuscript.md` |
| 5 | Technical report | Reproduction method text, process tables, failure tables (plan tokens, loop limits, billing, repair) | TR 7.2 historical grades after XC-12/XC-14; reproduction receipts after the legs run | L1 / A1, L6 / A6 | b71, b76, then T3 |
| 6 | REV tasks | R19-36: REV01-18 each complete, superseded, blocked with limitation, or transferred | REV-17 rerun on the filled text (XC-25) after fills | L7 / A7 | b77, then T8 `reviews.md` |
| 7 | Claim-reason-evidence reconciliation | R19-10 on b17, b3 and the matrix; assertion outline byte-identical; supporting and contrary rows keyed to reason ids | Evidence cells that need outcomes after T6 | L2 / A2 | b72, then T4 matrix rows (outline unchanged) |
| 8 | Limitations and negative results | b46 has 30 items; 24 ready now; merge with b60 §11.2-§11.5; b46 + MG-1141 silent fallback (new item: truncated roles fell back to offline silently, rc 0; RUL §70 @ 6a715d265, REG item 56, b81 @ 375d33afd) | 6 items marked [after T6] (b46 §3); the per-line truncation counts at T6 (§70 item 3) | L5 / A5 | b89, then T2 §8.3 and §11 |
| 9 | Not-run and not-estimable records | E32, E52, E44 (§69), E43, E63; E04 source c and E13 corpus part (not_estimable, RUL §19); E48 stored arm; R-3 P010 route failure (RUL §65); a DEV-row question for E52 and E31 (B49 §3 item 9) | E44 disposition; any quiet-window failure (recorded not_run, RUL §37); E15 attempt 4 | L1 / A1 | b71, then T5 `experiments.md` and T6 `deviations.md` (lead) |
| 10 | Lessons | b40 crosswalk (L01-L53) to requirements and MG ids; b63 E31 proposals; ranked by risk | Denominators that need final counts after T6 | L6 / A6 | b76, then T10 `findings-backlog.md` and T11 guide |

Rules that hold for every item: no paid run, no frozen edit, no sealed-file edit, T6/X06 release rules, no holdout
path, research quiet from the window start (XC-01). Every final number waits on T6.

## 6. Agent assignments: 8 lanes, 6-8 agents

**Common rules for every agent.** Work only in `C:/GIT/MidiGenesis/.claude/worktrees/research-paper`. One owned output
file each (b71-b78 below; the lead may renumber to the next free bNN). L4 and L5 are renumbered to b88 and b89 (b74 and
b75 are taken by the b70 critique and design v3); b71, b72, b73 and b76 are also taken by other notes, so the lead
assigns free numbers to L1, L2, L3 and L6 at launch. No edits to existing files, no commits (the lead
commits), no builds, binaries, tokens or paid calls. Read process fields only: exclude `result`, `result_outcome`,
cells.jsonl `status` and role-result tokens (`grep -v`), per RUL §53 and §65. Prune any path containing "holdout"
before searching. Stop at once at XC-01 (window start). Each output names its input pins, states unknowns, and ends
with a checkable acceptance list. Working notes merge into their T-target and are deleted by the MG-1099 map.

**With 6 agents:** merge L3 with L4 (one design-and-numbers author) and L7 with L6 (both hand-offs to engineering).
L8 stays separate and must not have authored any input it reviews.

| Lane / agent | Scope (R19 ids) | Pinned inputs (file @ commit) | Owned output | Acceptance (by reading the file) | Depends on | Access limits | Final destination |
|---|---|---|---|---|---|---|---|
| L1 Evidence closeout / A1 | Closeout inventory, XC-09 shell, T6 conditions, hash checks, not-run records (R19-01, 02 status part, 17 records) | B49 @ RP; B13 @ 66fc190a9; B21 @ 5caaf871c; B53 @ 77abdce13; b62 @ 1eb1ad657; X06 @ 26a7b404f; BLK @ 8e6d52316; RUL §19, §20, §37, §38, §53, §62, §65 @ ec61b93f8; REG @ 77abdce13; b56 tool @ c973e7c97; OPLOG (masked) | `agents-1210b/b71-closeout-inventory.md` | One row per entry (42), paid line (7) and post-RC1 lane: status, build id, intended / attempted / evaluable or "unknown"; 0 outcome values; C1-C20 each with an evidence line and time; paid-folder hash run result (count checked, count equal) | none to start; final after T6 | process fields only; out-repo read-only; no `find` in the window | T1 README closeout record; X06; T5 |
| L2 Publication utility / A2 | A-D reuse matrix, result-table shells, manuscript patch order, claim matrix (R19-09, 10, 25) | b40 @ 812556feb; b51 and b44 @ c34ad0cd4; b7 @ 87f48a926; `paper/manuscript.md` @ 05f1cd502; `paper/claim-evidence-matrix.csv` and `assertionoutline.md` @ 974ff9f07; `rev06-16-internal-paper-plan.md` @ RP | `agents-1210b/b72-publication-utility.md` | One row per experiment, four dimensions (identity and denominator, method validity, reproducibility, relevance) pass / partial / fail / unknown with source; counts per A-D; no percentage or publishability score; 20 claims covered; outline byte-identical | L1 for status; final after T6 | no outcome fields; manuscript read-only | T2, T3, T4 (matrix rows) |
| L3 Tool-study design / A3 | Turn part 4 §10 into the prospective amendment draft, working from b75 v3 (the detailed draft that follows part 4). Carry over the b47 sections part 4 §11 keeps (2.7, 3.2-3.4, 5.6-5.7, 7-9) unchanged; owner choices stay open (R19-07, 16, 28, 32) | part 4 of b70 @ 9af7b329b; b75 v3 @ 9af7b329b; b47 @ eb3e521dd; b54 @ 9dd0556c9; b19 @ f26e7dc61; b14 @ 71537325c; b9 @ c2d61381a; b42 @ 0bde4ae8d; STEER §13.R4 @ c75cc899b | `agents-1210b/b73-study400-design-closure.md` | Every [engineering confirms] marker has an MG id or "new" and one acceptance test; every [pending owner decision N] maps to a b42 item or a V3-k choice; two arms (T vs strong P+, part 4 §2, 19 matched rows); Q1-Q10 each with a planted pass and fail fixture; 0 sealed edits; no brief drawn | owner b42 items 1-3, 6-11 for freeze; engineering answers | no RC1 or O outcome; no brief generation | T9 `candidate-studies.md`; protocol 400-T at freeze |
| L4 Statistics and funding / A4 | Independent recomputation of the part 4 §8-§9 numbers (b47 prices as inputs); amendment B text (R19-19 check, 21) | part 4 §8-§9 of b70 @ 9af7b329b; b47 §3.5, §3.6, §5, §6 @ eb3e521dd; b11, b18 @ RP; RUL §36, §40, §60; `study400-funding-triggers.md` and amendments 001-004 @ RP (quote only) | `agents-1210b/b88-stats-funding-check.md` | Per-song costs (P+ 1.325, T 2.466, pair 3.791 mid; 0.6x and 2x rows) and n-fit rows recomputed or a defect logged; the part 4 §9 power table recomputed by an independent script (path, commit and sha256 stated); category-probability table recomputed; amendment B quotes old files with commit and sha256; triggers show no per-arm mean or sign | none; owner D-3 and b42 item 11 for activation | no spend; no keys; no outcome | T9; amendment B file after owner words |
| L5 Listening and limitations / A5 | One limitations-plus-discussion patch; O4 receipt template (R19-17 text, 24) | B46 @ d4f159ca3; B60 @ 2203c322b; RUL §70 @ 6a715d265 and b81 @ 375d33afd (MG-1141 fallback item); b5 @ bd650a915; b36, b43, b25 @ RP; `listening-plan-owner-60min-draft.md` @ RP; RUL §34, §44, §50 | `agents-1210b/b89-limitations-listening.md` | Each limitation has source and impact; negative and null rows sit beside favourable slots; 6 [after T6] items marked; listening template has eligible, selected, listened, missing, ties, duration, key-reveal receipt; no rating, no inference | T6 for 6 items; the owner session for listening fills | no audio rendered; no answer key opened | T2 §8.3 and §11; T5; T11 guide |
| L6 Engineering requirements with the lead / A6 | Lesson -> requirement -> MG id -> acceptance -> next-study use (R19-03, 18) | b40 §6 @ 812556feb; b22 @ 7be479b29; b6 @ 7c01540bd; b9 @ c2d61381a; b63 @ 9865d17f1; RUL §31-§35, §61-§65; STEER §13.R4 engineering section @ c75cc899b | `agents-1210b/b76-requirements-handoff.md` | Every lesson has source and denominator (or "unknown"); each requirement has one checkable acceptance; maps to MG-1101, 1127, 1128, 1129, 1133, 1134, 1135 (proposed), FS-A..D, NE5', NE6' or "new"; research allocates no id; lead confirms the mapping in writing | lead's dispositions; L3 markers | no product code read beyond cited lines; no MG allocation | T10 `findings-backlog.md`; hand-off to the lead via the PM |
| L7 Documentation, ledger, Spec Kit / A7 | REV01-18 closeout; RP feature plan RP-A..H; 19-file count (R19-36; b16) | `paper/ledger.json` @ 010fd163d; b16 @ 6ec6e43db; b1 @ d89c66ed8; `rev18-reconciliation.md` @ 6ebfbb92d; `rev-status-2026-12-09.md` @ a9fe7a9c6; X06 @ 26a7b404f | `agents-1210b/b77-rev-ledger-closeout.md` | Every REV row complete / superseded / blocked with limitation / transferred, with source; one proposed RP feature per group with all eight Spec Kit steps listed; 19-file count with protected files counted apart; no compact pilot | lead's RP allocation; owner D-10, D-11 | no ledger writes (lead only); no file moves or deletions | T8 `reviews.md`; research ledger (lead writes) |
| L8 Independent criticism / A8 | Red team of the 400 design and of the closeout drafts (R19-29, 33) | part 4 of b70 @ 9af7b329b (primary target) and b75 v3 @ 9af7b329b (b82, pending); b47 @ eb3e521dd and b54 @ 9dd0556c9 (to avoid repeats); b46, b60, b44; then b71-b77 at their commits | `agents-1210b/b78-independent-review.md` | At least one counterexample each for fairness, fidelity, measurement, budget, missingness, masking; at least 10 sampled closeout claims traced to source; each finding has severity and a requested disposition (fixed, deferred with id, rejected with reason); an outcome-blindness audit of b71-b77 | starts now on part 4 and v3; closeout part after L1-L7 drafts | must not have written any input; no outcome fields | T8 `reviews.md` |

Start order: L1, L3, L4, L6, L7 and L8 (part 4 and v3 part) now. L2 and L5 now on their outcome-free parts. All agents park
blocked rows and continue on ready ones. All stop at XC-01.

## 10. Answers to 13.R3 Q1-Q8, refreshed (12:40 EST)

Facts changed since B29 (fed116b43): B49 snapshot (8 of 40 final), now 9 of 40 (B80); E44 halt at 12:03:33, then
E44 not_run of record with an approved analysis-only rerun (RUL §69, §71); the MG-1141 silent fallback (RUL §70); RUL §39-§65 (O-min = T0,
§39; lane O GO and parallel run, §61, §63, §64; Holm wording, §60; spend gap, §62; R-3 P010, §65; T2, §55-§56 by number
only); b47 revision 2 (primary Y = A1 / R, pilot cap 55), superseded as the primary by part 4 (binary complete-song endpoint, two arms); 13.R4 agreed direction (arms P, P+, T; spend only after a new
dated cap and new keys after Dec 13) (research now proposes two arms, part 4; see part 11 D9).

**Q1. What is released, and what remains before T6/X06?**
Released: the set in 1.1. Not released: the outcomes of the 6 entries that ran. Remaining: 31 offline entries (25 in the normal driver,
6 in the quiet window) and the E44-r2-analysis record, then the X06 five items and the before rows in 1.2. Earliest T6
about Sun 12-13 08:00 EST; likely 11:00-15:00 EST. **Unknown:** whether the normal driver, held at E13 for E44-r2-analysis,
ends before Sat 23:59. Evidence needed: the E44-r2-analysis log and the driver's end time in OPLOG.

**Q2. RC1 as an internal first draft, with A-D reuse and a lesson crosswalk?**
Yes (unchanged). Seeds exist: b40 (A-D and L01-L53), b46, b60, b44, b51. Remaining REV work is R19-36 (L7) and the
REV-17 rerun on the filled text (XC-25). Final acceptance: every registered entry has a result or a final disposition
with its reason; every A-J slot filled or "unknown"; assertion outline byte-identical; every accepted lesson has a
requirement and an MG id or "new"; the draft is finished even if the new study is blocked.

**Q3. Endpoint, P/T route, tool subset, turn budget, terminology?**
**Revised 12-10 (part 4 is research's position).** The owner's complete-song question governs. The primary is a
binary qualification endpoint with ten components, each independently checked (part 4 §5). There are two arms: T
against a strong plan-only P+ matched on 19 resources (part 4 §2). One equal ceiling applies, and a stop at it is a
failure. Every attempt and turn counts, the MG-1101 final turn included. The tool set is route-native, fixed from the
lead's role bindings within the 16-per-role and 20-per-request caps, with no `evaluate_*` metric tools (part 4 §6). The
wording is "in-process song tools", with no MCP claim before MG-1135 passes. The b47 window share is a descriptive
secondary at most. Still needed from engineering: the part 4 §6.4 items, the fixed-subset flag (MG-1133, FS-B: fixed tool subset, turn bound, brief inputs, plus the
unallocated FS-D strict removal of `metrics_catalog` and `evaluate_*`),
MG-1101, MG-1128, MG-1129 and the independent oracle. **Open:** b47's [engineering confirms] items carry over where the
route is reused.

**Q4. Does 400 USD fit?** (Revised 12-10, part 4 §8.)
Funding is 40/300/60 with two arms. At b47's mid planning prices a pair costs about 3.79 USD, so about 70 pairs; at
the low price about 130; at the high price no-go under the 60 floor. n is set from all-attempt pilot cost, never from
pilot outcomes. **Unknown:** real prices at freeze, real input sizes and the all-attempt cost distribution (from the
lead). Evidence needed: the 0 USD local pre-pilot counts, then the pilot.

**Q5. O4 receipt, selection, key separation, missing ratings?**
Unchanged: at most 20 pairs, one per brief, seed 20261210; A/B order seed 20261211; 45 s excerpts, pad never shift;
one session of at most 60 minutes; key outside the listening folder; Part B excludes O and O-min songs; missing ratings
reported as missing; no redraw after ratings start; no sign test (RUL §34, §44; b5). BS.1770 loudness check done (RUL
§50). **Unknown:** session date and the number of eligible complete pairs. Evidence needed: lane O's end and the
MIDI lane's complete-pair count.

**Q6. Reconcile the 40 R19 handles.**
B29 §3 is replaced by part 5 §5.3 (revised to part 4). Section 6 maps the live tasks onto 8 lanes. Live at 0 USD:
06, 07, 10, 15, 17, 19, 28, 29, 32, 36 (06 waits in part on the lead's part 4 §6.4 items). Blocked on evidence: 01, 02,
09, 25, 26, 27, 33. Blocked on engineering: 11. Blocked on the owner: 16, 21, 24, 30. Consolidation into 19 research files through the MG-1099 map; no `r19-work/` folder.

**Q7. Separate ledgers, compact pilot, G10.**
Unchanged. Separate RP and MG ledgers (b16 option C); all eight Spec Kit skills; no compact pilot (it needs an 11.10 Q5
amendment); 13.R4 defers H8. Research's count is 19 files; no position on the nine-file manual. **Unknown:** owner
answers D-10 and D-11 (b42 items 15-17, 19).

**Q8. First Round 8 main batch.**
Engineering and the PM own it. Research's only condition: no Round 8 merge into main before T6 YES, and no merge,
gate or build in the quiet window. 13.R4 item 4 gates the first batch after T6 with EBR-007 recorded first.

<!-- part-2-reuse.md -->
# B70 part 2: reuse classification of every RC1, supplement, MIDI-lane and post-RC1 line under the A-D dispositions

Doc-only research agent, 2026-12-10, written 12:08-12:45 EST (plain `date`). Draft for the research lead. It refreshes
the reuse classification of `agents-1210b/b40-reuse-and-crosswalk.md` §1-§5. b40's crosswalk (§6, L01-L53) is not
repeated; lesson ids below point into it.

Nothing was built, run, sent, spent or committed, and no existing file was edited. No holdout path was opened, listed
or searched.

**Outcome-blind.** This note states no RC1 registered-entry outcome, adherence value, estimate, interval, rank or
verdict. No `result`/`result_outcome` field, result.json, result.md or analysis output was read for it. Rulings that
hold results (§29, §36 item 3, §55) are cited by number only; §55 was not read. Post-RC1 exploratory lines (T1, T1b,
T2, RR, O) are described by process facts and rulings numbers only. No row is classed by whether its result is
favourable: every class below rests on design, process, provenance and measurement facts that exist whatever the
result is.

## 0. Sources

- **DEF** = the A-D disposition definitions in `docs/lab/engineering/steer.md`, section "13.R3 ChatGPT", §2
  ("Assessment and transition from exploratory study to peer-reviewed research"), at `origin/round8/integ` c75cc899b,
  lines 724-729, with the four assessment dimensions in the paragraph above the table (line 722) and the closeout
  sequence (lines 714-720). origin/main's steer.md (711 lines) does not yet hold section 13; the section was found on round8/integ.
  b29 §1 records research's acceptance of the A-D classification; the 13.R3 task R19-09 (steer.md line 811) asks for
  "one row per entry; four validity dimensions with evidence; counts by disposition and unknown; no made-up useful
  percentage".
- **RUL** = `rulings-2026-12-10.md` §1-§54 and §56-§64 (§55 skipped) @ bf62f47d6; the b84 revision adds §69-§71 @
  531a64398 (E44, silent fallback). **REG** = `rc1-disclosure-register.md` @ 77abdce13 (§1.2
  caveat codes, §3.1-§3.3 counts and direction answers, addenda items 7-54, "Still open" list).
- **b33** E31 notes and exits (@ f018dd0a5); **b38** E31 paper impact (@ 9cc1ed6d4); **b46** limitations draft (30
  items, @ d4f159ca3); **b40** (@ 812556feb) the earlier
  A-D (design-reuse) classes and crosswalk L01-L53; **b49** T6 status snapshot (11:49 EST, process fields only, @
  3aee0fd16); **b80** merged T6/X06 checklist (@ dba6bbd4c, E44 and offline status only); **b81** MG-1141 acceptance (@
  375d33afd).
- **REGTXT** = `docs/lab/round6/experiments-r6.md`, read for each entry's title, evidence weight, primary-metric name
  and registered units only (no results exist there), @ 1af4e2482.
- **s2** = `steer13/s2-midi-lane.md` (M-batch attempt counts); **T1B** = `t1b-protocol.md`; **MLP** =
  `midi-lane-studies-protocol.md` (T1, T2 design); **RRP** = `rr-replication-protocol.md` (via RUL §22, §52, §58). These
  four are read as at research/paper bf62f47d6, the tree this part was written from.

## 1. The definitions, and how b40's classes map to them

The owner-steering definitions (DEF, verbatim column headings, wording shortened):

| Disposition | What belongs here | How it may be reused |
|---|---|---|
| **A** credible exploratory quantitative result | Valid eligible analysis, complete accounting, exact provenance, defensible measure. Nulls count equally. | Cited as exploratory prior evidence or context in a future paper, if publication is later approved. Never added to new primary data. |
| **B** technical or methods result | Deterministic replay, guard falsification, route-limit failures, budget or plan failure, mock or interop, measurement test. | System and methods description, new requirements, acceptance tests, protocol feasibility. Not musical superiority. |
| **C** uncertain but instructive | Confounded settings, incomplete pairs, unreliable metric, corrected or changed route. | Explicit limitation and a next-study design hypothesis. No effect claim beyond permitted scope. |
| **D** not usable for an effect | Not run or not estimable, unresolved identity or measurement, missing denominator. | Report the disposition and a prevention requirement. Never estimate an absent effect. |

**Mapping from b40 (assumption made explicit).** b40's A-D were a *design-reuse* scale (A reusable as is, B reusable
with a named fix, C redesign, D drop). DEF's A-D is an *evidence-disposition* scale. The two axes are not the same,
so b40's letters are not carried over. They are kept in a column (b40) for traceability. Typical correspondences,
not rules: b40 A on a check, census or by-construction entry becomes DEF B; b40 A or B on a contrast becomes DEF A
when the measure has no rated-"Yes" caveat; b40 C (redesign) becomes DEF D where the primary is not estimable; b40's
B "fix needed" stays a follow-up, not a class.

**Classification rules used here** (fixed before any row was written):
1. D when the registered primary was not run or is not estimable on the build (process fact), or identity or the
   denominator is unresolved.
2. B when the entry's evidence weight is `check` or `by_construction`, or its primary measures the system, a guard or
   an instrument (replay, fault grid, fuzz, refusal, egress, round trip, recovery, timing, detector or checker
   calibration, metric behaviour). DEF lists "measurement test" under B.
3. A when the entry is a `contrast`, `census` or `reanalysis` with a musical, adherence or model-behaviour estimand,
   and no caveat in REG is rated "Yes" for its primary.
4. C when rule 3 applies but REG rates a caveat "Yes" on the primary, or the arms are confounded or incomplete by
   design or by process (bundled settings, order confounded with a factor, seed-incomplete arms, a corrected or
   changed route, a run stopped short of its planned rows).
5. A row is **final** only when no later event can change its class (rule 1 facts, a closed line, a confound fixed by
   process). Every other row is **(prov.)**: its class is the one the row takes if the entry completes as registered
   and passes research's post-run checks (XC-09, T6). A failed run moves a provisional row to D. Provisional rows are
   counted only as a number awaiting T6, never as a share.

**Dimension codes** (DEF's four dimensions, with methodological and measurement validity split as the brief asks):
P pass, Pa partial, F fail, U unknown. Columns: **Prov** traceable identity and denominator; **Meth** methodological
validity; **Meas** measurement validity; **Rep** reproduction status; **Rel** relevance to the next question (the 400
USD prospective full-song tools comparison, the part 4 design). U is the honest value for any run that has not ended.

Reproduction status for every RC1 offline entry is the same and is not repeated per row: no exact recomputation or
cross-platform leg has run yet; the order is Windows, then WSL, then macOS, after T6 (rev13-reproduction-plan.md;
DEF closeout step 2). "Rep" therefore shows U unless a row says otherwise.

## 2. RC1 offline entries (42 registered)

Denominators are process counts only. **Intended** = registered units (REGTXT). **Attempted** = run attempts in the
operator records (b49; RUL §5, §19, §38). "r2" is the offline driver's second-pass folder. Queued = no attempt yet.

### 2.1 Status, denominators and dimensions

| Entry | Weight | Run status (process, b49 11:49 EST) | Intended (registered units) | Attempted | Prov | Meth | Meas | Rep | Rel |
|---|---|---|---|---|---|---|---|---|---|
| E01 | check | queued | engine fixtures + 24 songs x 3 seeds, 3 configurations | 0 | U | P | P | U (is itself a determinism census) | low |
| E02 | contrast | ran, complete (r2, untracked at snapshot) | n = 24 briefs, paired full vs flat, 5 seeds | 1 (r2) | P (manifest) | Pa (K-EXP, K-COR) | Pa (KEY secondary; EVAL) | U | high (plan ablation) |
| E03 | contrast | ran, complete | n = 24 songs, 11 levels x 3 seeds per parameter | 2 (attempt 1 wrong_build) | P (b20 integrity PASS) | P | Pa (EVAL; one "Unknown") | U | medium |
| E04 | contrast | queued; condition (d) lifted (RUL §19) | n = 24 songs; 672 planted positives | 1 (wrong_build) | Pa (source c not_estimable: corpus absent) | Pa | Pa (EVAL) | U | medium (detector feeds E31/E32) |
| E05 | contrast | queued | 600 invalid items (900 total) | 0 | U | P | Pa (EVAL) | U | medium (validator in the route) |
| E06 | contrast | queued, quiet window | n = 300 adjacent pairs | 0 | U | P | P | U | low |
| E07 | check | queued | census: fixtures + songs + accepted plans | 0 | U | P | Pa (FMT; EVAL; K-COR) | U | medium (SMF export of songs) |
| E08 | contrast | ran, complete | n = 1000 kills | 2 (attempt 1 wrong_build) | P (b20 integrity PASS) | P | P | U | low |
| E09 | check | queued | 24 briefs x 20 seeds | 0 | U | P | Pa (CF, GAME, DEF, MAP, NOPORT, CONF) | U | high (seed variance for planning) |
| E10 | contrast | queued | n = 24 songs x 3 seeds per arm | 0 | U | P | **F risk** (KEY rated "Yes"; DEF, MAP "Unknown") | U | high (metric gaming) |
| E11 | census | queued | n = 48 pools of 32 | 0 | U | Pa (pools from one plan, weight census) | Pa (KEY, CF, GAME) | U | medium |
| E13 | census | queued | all recorded calls in the source census | 0 | U | Pa (K-EXP: census known before analysis) | P | U | high (token-cap stops, L11-L13) |
| E14 | check | queued | 21 cells (+10 repeats each) | 0 | U | P | P | U | medium (fault states) |
| E15 | check | 3 failed attempts; attempt 4 last in the quiet window | 24 briefs, full offline flow | 3 | Pa (attempts 1-2 refused, 3 timed out) | P | Pa (rated "Yes": can miss, never invent, a connection) | U | low |
| E17 | contrast | ran, complete (r2, untracked at snapshot) | n = 24 songs x 5 seeds | 2 (attempt 1 wrong_build) | P (manifest) | Pa (K-EXP) | Pa (KEY, KEY1, HCPAC "Unknown") | U | medium |
| E26 | check | queued, last | census of every bundle file | 0 | U | P | P | U (is itself a rerun-identity check) | low |
| E29 | contrast | queued, quiet window | n = 24 briefs x 5 seeds per arm | 0 | U | Pa (K-RUN, K-EXP) | Pa (KEY, CFIT "Unknown") | U | high (loop vs best-of-N at matched compute) |
| E31 | contrast | ran, complete; primary has no source on the build (RUL §42) | n = 24 album briefs x 3 seeds x 6 tracks per arm | 1 (r2) | P (manifest; 3,115 files) | **F** (B = C by construction, material deviation; briefs share 5 of 6 songs) | **F** (`album links` absent; A's order secondary no source; `meanOr0` false zero, RUL §46, §49) | U | medium (album design input only) |
| E32 | contrast | recorded not_run, analysis_error (frozen build) | 2-fold cross-fit, 24 songs | 1 (r2) | P (manifest; bundle split) | P (registered rule) | **F on frozen build** (writer refused a non-finite value, RUL §25) | n/a (see §4, E32 lines) | medium (duplicate guard) |
| E34 | by_construction | queued | 240 planted + 240 benign per mock arm | 0 | U | P | P | U | medium (tool-safety basis for T arm) |
| E35 | by_construction | queued | every audited tool x 200 inputs x 2 paths | 0 | U | P | P | U | high (read-only tool schemas) |
| E36 | by_construction | queued | up to 200 (role, script) cases + benign | 0 | U | P | P | U | high (propose-only, subsets, limits) |
| E39 | census | queued, after its primaries | up to 216 specifications per primary | 0 | U | Pa (only part of the primaries representable in M-2, FZ-12) | P | U | low |
| E41 | check | queued, quiet window | 24 songs x 3 seeds x relations + 1,000 generated cases | 0 | U | P | Pa (ACC-REL declared wrong before the run; REL "Unknown") | U | medium (metric invariances) |
| E42 | check | ran, complete (r2, untracked at snapshot) | 240 brief-paraphrase pairs | 1 (r2) | P (manifest) | P | P | U | medium (offline parser, P arm) |
| E43 | contrast | not_run, sealed (OD-R8-1; registered disposition) | n = 12 songs (registered) | 0 | P (disposition recorded) | n/a | n/a | n/a | medium (construct sensitivity; kept under OD-R8-15) |
| E44 | census | recorded not_run, analysis_error (runner exit 7; `entry analyze` hit the 900 s bound under load, RUL §69) | 24 song clusters | 1 (r2) | P (process record) | P | Pa (DEF, MEL2 "Unknown") | n/a (see §4, E44 line 2) | medium |
| E46 | census | queued, quiet window | 35 cells x 7 stages x 30 iterations | 0 | U | P | Pa (K-QW load) | U | low |
| E47 | contrast | queued | n = 24 songs, 288 planted pairs | 0 | U | Pa (two registered pairs exposed by a product test, MAT row 31) | P | U | medium (critique recall) |
| E48 | check | queued | 600 labelled statements | 0 | U | P | Pa (EVAL) | U | medium |
| E49 | check | queued, quiet window | 80,000 cases | 0 | U | P | P | U | low |
| E50 | contrast | queued | about 1,000 items x 4 arms | 0 | U | P | P | U | high (repair turns, N = 3 budget) |
| E51 | check | queued | >= 200 + 200 per rule, 10 rules | 0 | U | Pa (reference-limit disagreement disclosed) | Pa (EVAL) | U | medium |
| E52 | contrast | recorded not_run, method_not_validated (exit 7) | 4,320 passages + 720 contradiction cases | 1 (r2) | P (manifest; bundle split in two) | **F for its data** (fewer clusters than the method's validated minimum, RUL §38) | Pa (KEY, KEY3) | n/a | high (key verdict feeds 8 primaries) |
| E56 | reanalysis | queued | n = 30 prompts per provider | 0 | U | **Pa/F** (tools arm at seed 7 only; tools offered, not used) | Pa (KEY, R7F "Unknown") | U | high (direct vs tools, seen data) |
| E57 | reanalysis | queued | n = 30 prompts per provider at seed 2026 | 0 | U | Pa (SEED7, TOOLS, MODE) | Pa (KEY, KEY3 "Unknown") | U | high |
| E58 | reanalysis | queued | all accepted recorded plans (X8 count) | 0 | U | Pa (K-EXP, K-COR) | P | U | medium (recompile drift) |
| E59 | contrast | queued | 24 songs vs 216 controls | 0 | U | P | **F risk** (CW-SMF, CW-LOOP, DEF rated "Yes") | U | high (trivial controls for the metrics) |
| E60 | by_construction | queued | 120 planted cases | 0 | U | P | P | U | low |
| E63 | contrast | not_run, sealed (OD-R8-1; registered disposition) | n = 40 vs 30 (registered) | 0 | P (disposition recorded) | n/a (`tost_paired` waits for exact HL, RUL §21) | n/a | n/a | medium (kept under OD-R8-15) |
| E64 | check | queued | 24 songs x 10 conditions | 0 | U | P | Pa (DEF, FMT "Unknown") | U | medium |
| E65 | check | queued | 23 presets x 24 briefs | 0 | U | P | Pa (EVAL) | U | low |

"F risk" means REG rates a caveat "Yes" before the run: the caveat can move the primary's sign or verdict (REG §3.3).
It is a measurement-validity finding about the instrument, not about any result.

### 2.2 Disposition, uses, limits and follow-up

Pub = publication value (as DEF's reuse column allows: "prior" = exploratory prior evidence or context; "methods" =
system or methods description; "limit" = limitation and design hypothesis only; "none"). Eng = engineering value
(b40 lesson ids or MG ids).

| Entry | Disposition | b40 | Pub | Eng | Limits (REG codes; b46 items) | Follow-up |
|---|---|---|---|---|---|---|
| E01 | B (prov.) | A (prov.) | methods (determinism scope) | determinism scope for C20 | X2 one toolchain, one machine; arm 3 excludes portable_math | Cross-platform legs after T6 |
| E02 | A (prov.) | A (prov.) | prior | plan-ablation design input (P vs P+ side table only) | K-EXP, K-COR (regenerated corpus); EVAL | XC-09 check; slot fill after T6 |
| E03 | A (prov.) | A | prior | parameter adherence of the engines | EVAL; one "Unknown" caveat | XC-09 check |
| E04 | B (prov.) | B (prov.) | methods (detector recall) | L44 corpus source; PB-44 | source c not_estimable (corpus absent, RUL §19) | Name the corpus source (PB-44, unallocated) |
| E05 | B (prov.) | A (prov.) | methods | validator false-pass rate for the route | EVAL | none beyond run |
| E06 | A (prov.) | A (prov.) | prior | lock and scope contract | K-RUN load; quiet window | Quiet window; not_run if it fails (RUL §37) |
| E07 | B (prov.) | A (prov.) | methods | SMF export loss for song keeping | FMT; K-NR part | none beyond run |
| E08 | B (prov.) | A | methods (fault injection) | durability evidence | kill moments are design timeouts (b20) | XC-09 check |
| E09 | B (prov.) | A (prov.) | methods (metric variance) | seed variance for sample-size planning | CF composite; GAME; DEF | Name C_F in every report (REG top caveat 3) |
| E10 | C (prov.) | A (prov.) | limit | metric gaming lesson | KEY rated "Yes" (a spurious key pass can hide an adherence fall) | Independent key check before any reuse (L29 group; not covered by MG-1129, which is the Newcombe fix) |
| E11 | A (prov.) | B (prov.) | prior (descriptive) | ranker choice | pools are seeds of one plan (weight census); CF, GAME | Pools from independent plans for any reuse |
| E13 | B (prov.) | B (prov.) | methods (token-cap stop census) | L11-L13, MG-1128 | K-EXP census known before analysis; K-COR; SEED7 | none beyond run |
| E14 | B (prov.) | A (prov.) | methods (mock fault grid) | provider fault states | mock only; no real transport | none beyond run |
| E15 | B (prov.) | B (prov.) | methods (egress canary) | L49, L50; SWEEP item 2 | can only miss a connection (one-way bound); 3 failed attempts disclosed | Attempt 4 last in the quiet window; not_run if it fails |
| E17 | A (prov.) | A (prov.) | prior | seam lesson for section joins | KEY1, HCPAC; K-EXP | XC-09 check |
| E26 | B (prov.) | B (prov.) | methods (rerun identity) | L45 bundle split | bundles > 100 MB need a split route | PB-18 split route (unallocated) |
| E29 | A (prov.) | A (prov.) | prior | loop vs one-shot at matched compute | KEY, CFIT "Unknown"; K-RUN; quiet window | Quiet window |
| **E31** | **D (final)** | C | limit; C18 "not evaluated in RC1" (b38 §3; RUL §46, §53 K5) | L38-L41; two Round 8 ids (product `auto log`, new E31 entry, RUL §49); `meanOr0` fix | material deviation (B = C by construction); briefs not independent; primary without source; false zeros reported as "no source" | New album design (b40 C); never report the B vs C number |
| **E32** | **D (final, frozen line)** | B | registered record only; see §4 for the separate lines | L28 writer fix c268946b9; MG-1111 | analysis_error on frozen build | Lines 2-3 in §4 |
| E34 | B (prov.) | A (prov.) | methods (containment by construction) | tool-safety basis | constructed corpus, scripted mock | none beyond run |
| E35 | B (prov.) | A (prov.) | methods | schema rejection for read-only tools | sample from a declared generator | none beyond run |
| E36 | B (prov.) | A (prov.) | methods | propose-only and subset enforcement | census of declared cases | none beyond run |
| E39 | C (prov.) | B (prov.) | limit | robustness method reusable | only part of the primaries representable (FZ-12) | Representability in the multiverse spec (unallocated) |
| E41 | B (prov.) | A (prov.) | methods (metamorphic census) | relation declarations | ACC-REL declared wrong before run; REL; quiet window | Correct the velocity relation before reuse |
| E42 | B (prov.) | A (prov.) | methods (parser robustness) | offline parser for P arm | brief cluster bootstrap scope | XC-09 check |
| **E43** | **D (final)** | A | none in RC1 | design kept (OD-R8-15 "keep") | not run (registered disposition) | Reuse only under OD-R8-15 conditions |
| **E44** | **D (final)** | A (prov.) | registered record only; see §4 for the analysis-only rerun | metric selection | not_run of record (operational timeout under contention, not a property of the method, §69); DEF, MEL2 "Unknown"; K-COR | E44-r2-analysis beside the not_run, never in its place (§69, §71) |
| E46 | B (prov.) | A (prov.) | methods (timing) | performance scaling | one host; load (quiet window) | Quiet window |
| E47 | B (prov.) | B (prov.) | methods (critique recall on planted faults) | L42 | two registered pairs exposed before the run | Fresh pairs for any reuse |
| E48 | B (prov.) | A (prov.) | methods | checker validity | EVAL | none beyond run |
| E49 | B (prov.) | A (prov.) | methods (fuzz census) | grammar robustness | K-QW timeouts; seed guard | Quiet window |
| E50 | A (prov.) | A (prov.) | prior | repair-turn budget (N = 3) | item population is the declared seeding procedure | none beyond run |
| E51 | B (prov.) | B (prov.) | methods | theory-checker limits | reference-limit disagreement | Agreed limits (unallocated) |
| **E52** | **D (final)** | C | limit; design finding "under-clustered for its method" (RUL §38) | L29 (no general minimum-n check) | registered guard stopped it; no re-analysis in RC1 | Redesigned entry with enough clusters (post-run backlog) |
| E56 | C (prov.) | B (prov.) | limit | direct vs tools prior for v2 sizing (descriptive only) | SEED7 (tools arm seed 7 only: incomplete pairs); TOOLS (offered, not used); K-EXP | Description only, limits stated |
| E57 | C (prov.) | B (prov.) | limit | parser-only route baseline | SEED7, TOOLS, MODE; KEY3 | as E56 |
| E58 | B (prov.) | B (prov.) | methods (recompile drift census) | provenance and drift lesson | K-EXP, K-COR | none beyond run |
| E59 | C (prov.) | A (prov.) | limit | metric controls; composite meaning differs by route | CW-SMF, CW-LOOP, DEF rated "Yes" | Composite redesign before any reuse |
| E60 | B (prov.) | A (prov.) | methods (stale-base refusal) | edit contract | documented property, census | none beyond run |
| **E63** | **D (final)** | B | none in RC1 | `tost_paired` exact HL (PB-39) | not run (registered disposition) | Reuse only after the HL fix and OD-R8-15 |
| E64 | B (prov.) | A (prov.) | methods (null control) | metric null invariance | DEF, FMT "Unknown" | none beyond run |
| E65 | B (prov.) | A (prov.) | methods (preset invariant) | preset routing | EVAL | none beyond run |

## 3. RC1 paid lines (RP-031 and the supplement R-1..R-6)

Process facts only: RUL §2b, §3b, §4, §20.1-§20.7, §23, §24; b49 §2.1. No adherence value, ITT or per-protocol number
is stated. Intended denominators are cells as registered; attempted = cells dispatched per the end checks.

| Line | Run status | Intended | Attempted (process) | Prov | Meth | Meas | Rep | Rel | Disposition | b40 | Pub / Eng | Limits / follow-up |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | ended 12-09 | arms A-D on the tuning prompts | per stage-1 logs | Pa (two held reservations not traceable to a request, RUL §24) | P | P | U | high | B (prov.) | B | methods; L19 (PB-36 reservation journal) | Held reservations disclosed; journal is backlog |
| RP-031 stage 2 | recorded PASS (block end 22:18:02 EST 12-09) | P001-P030 x arms A, B, C, D (k = 10) | all cells; plan-refused cells 0 under ITT (RUL §20.1, §20.6) | P | Pa (arm C cell rule settled mid-lane, before any adherence value, §20.6) | P | U | high | A (prov.) | B | prior (bench, tuning prompts); L14, L15 | RUL §20.7: per-protocol C vs B not estimable; stated as such, no substitute. MG-1141: truncated roles fell back to offline silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays provisional on it (RUL §70). |
| R-1 (B2-B4) | recorded PASS (T3) | arm B, seeds 2-4 | 2 end-check files, 0 FAIL | P | Pa (tool bound 2 under the registered limit) | P | U | high | B (prov.) | C | methods (route-limit behaviour); L14, MG-1101 | No per-protocol row (§20.7); v2 uses N = 3 with MG-1101 inside N |
| R-2 (A-low, A-high) | recorded PASS (T3) | arm A at two effort levels | 3 end-check files, 0 FAIL | P | **F for the effort contrast** (levels ran after the medium cells: drift confounded with effort) | P | U | medium | C (prov.) | B | limit; L36 | Interleave effort levels (v2 NE6' rotation) |
| R-3 (C3) | recorded PASS (T3) | arm C extra sample, P001-P030 | 30 end-check files, 1 FAIL allowed under amended K07 | P | Pa (three segments after a 39 s false stop; two M1 songs inside the pause, RUL §20.8) | P | U | high | A (prov.) | B | prior; L23 own-PID rule | Disclosed; segments do not change cells. MG-1141: truncated roles fell back to offline silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays provisional on it (RUL §70). |
| R-4 (C-low, C-high) | recorded PASS (T3) | arm C at two effort levels | 60 end-check files, 0 FAIL | P | P (order alternated by brief, S4) | P | U | medium | A (prov.) | B | prior; plan-refusal class (MG-1128) | Per-effort plan refusals are descriptive only (RUL §4). MG-1141: truncated roles fell back to offline silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays provisional on it (RUL §70). |
| R-5 (D2) + D1 rank | recorded PASS (T3); D1 audited PASS | arm D retest draw; 30 offline rank lines | 1 end-check file; 5 rank runs on the same folders | Pa (earlier rank outputs overwritten; final outputs audited, RUL §23) | P | P | U | medium | A (prov.) | B | prior; L25 one folder per attempt | D1 exact command line still open (REG open 2) |
| R-6 (C4) | recorded PASS (T3), clean end | arm C, P001-P015 | 15 end-check files, 0 FAIL; re-hash 46/46 | P | P | P | U | high | A (prov.) | A | prior | Counted in slot A, named apart (RUL §60 U-10). MG-1141: truncated roles fell back to offline silently (rc 0); per-song model-written share unknown until the b81 retroactive bound is applied; class stays provisional on it (RUL §70). |

Spend for the evidence lane reconciles to the wire logs with difference 0.000000 (RUL §20.2); the later share-minus-
ring residue (about 6.40 USD) is "unreconciled, under review" (RUL §62). That residue is a provenance limit for the
cost tables, not for any cell.

**Silent offline fallback (MG-1141; RUL §70 @ 6a715d265; REG item 56).** At 3190b5597 a role reply truncated at
max_tokens is refused (role.cpp:422), the specialist falls back to the offline generator without saying so
(specialist_util.cpp:161-163) and the song still ends rc 0. A song counted as model-written can therefore contain
offline-generated parts, and no field records which. RUL §70 makes this a measurement limit for every paid line that
counts or scores model output (RP-031, R-1..R-6, the MIDI lane, T1/T1b/T2, RR and O); REG item 10 lists 39 truncated
role answers in RC1. No class is changed now (§70 item 3); the A (prov.) classes of the paid lines stay provisional on
the b81 retroactive bound (truncated sends per cell, an upper bound on fallen-back roles), applied at T6.

## 4. Post-RC1 lines, E32 lines and the MIDI lane

All lines here are exploratory and are never pooled with RC1 (RUL §1, §60 U-6). Disposition uses the same rules.

| Line | What it is | Run status (process) | Intended | Attempted (process) | Prov | Meth | Meas | Rep | Rel | Disposition | b40 | Pub / Eng | Limits / follow-up |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| T1 | bench tools vs direct at limit 6, frozen build | done; re-reported under true method 10 (RUL §36, §40 N1) | one bench line, 120 cells (MLP) | one line | P | P (method corrected and disclosed) | P (bench plans, tuning prompts) | U (RR pending) | high | **A (final)** | B | prior, labelled bench, not full songs; MG-1129 | Seen tuning prompts; never used as an established full-song effect (DEF §3 A) |
| T1b | tools@6 vs tools@12 | L1 ended; L2 onward queued (RUL §27, §52, §58) | L1-L6 (60 medium + 30 high pairs, T1B) | L1: 30 cells | Pa (driver pin replaced by a read credit-gate change, RUL §23) | P | P | U | medium | A (prov.) | B | prior; L22 | Cap stop ends the study (T1B); verdict wording RUL §45, §49 addendum |
| T2 | role tokens x role turns, reserve build | **closed at 6 of 24 blocks** (24 of 96 rows; range set at launch; RUL §56) | 96 rows | 24 rows; rows 3-24 rerun as the same cells after a 0-token credit refusal (RUL §31, §32) | Pa (key and folder facts per run partly "unknown", RUL §50) | Pa (driver replaced twice; reduced-cap rule corrected before reading, §41) | Pa (several fields not recorded, §35) | U | medium | **C (final)** | B | limit (incomplete planned rows); L17, L24, MG-1128 | Blocks 7-24 not run (outcome-informed extension refused, §56) |
| RR | replication of T1 (RR-1a, RR-1b, RR-2..RR-5) | GO after item 47 (RUL §58); not started at the sources' time | RR-1: 2 arms x 30 prompts x 2 seeds | 0 sends (gap-test refusal, nothing sent, §52) | P (drivers read, shas pinned) | Pa (split by seed changes order only, §52) | P | n/a (it is the replication leg) | high | A (prov.) | B | prior; MG-1129 | Same briefs, new seed labels: not independent of T1 (DEF R row) |
| O (F vs O) | optimised settings vs frozen, MIDI lane | GO (RUL §61, §63, §64); runs in parallel on key-5 | 40 O songs (80-row order file with O-min) | not in the sources | P (wrapper, driver, order file shas) | **F for isolating a factor** (several settings bundled, §27) | Pa (form guard reports only, §34 O-g) | U | medium | C (prov.) | C | limit; design input (PB-59); the part 4 design has two arms (T vs P+), P vs P+ only as a 0 USD side table | Labelled exploratory; contention with frozen lines disclosed (§64) |
| O-min (T0) | tools-off pilot on development briefs | GO with O | 40 songs | not in the sources | P (binary 65bcd68d7, §39, §47) | Pa (role-turn context can differ between arms, §39) | P | U | high | C (prov.) | B | limit; FS-D hash-matched prompts (L37) | Skipped rows under cap priority are missing, not failures (§61) |
| E32 line 2 | corrected-build re-analysis (deviation item 46) | recorded, verified (RUL §28, §29) | E32-r2's recorded inputs | 1 analysis-only run (+1 rc 5 attempt for missing fixtures, disclosed) | P (3,682 inputs hash-verified; route envelope equal) | P (registered rule, RUL §25) | P | P (byte-identical on finite fixtures, §28) | medium | **C (final)** | B | limit beside the frozen not_run; writer fix c268946b9 | "Corrected or changed route" by definition; never a frozen-build result |
| E32 line 3 | exploratory rerun after MG-1111 | planned (RUL §25 (ii), §29 correction) | as registered | 0 | n/a | n/a | n/a | n/a | medium | not classed (not started) | B | MG-1111; b35 rerun protocol | Dated constants note before the run; labelled exploratory |
| E44 line 2 | analysis-only rerun E44-r2-analysis on the recorded calls (deviation item 49) | approved (owner ~12:13 EST, RUL §69; script GO, §71); not run at b80's check; runs at the driver's E13 boundary with builds held (§71 addendum) | E44-r2's recorded calls | 0 | n/a | n/a | n/a | n/a | medium | not classed (not started) | - | frozen 3190b5597 mg_evidence, identical command and 900 s bound | Reported beside the frozen not_run, never in its place; a second timeout is reported as is (§69) |
| M0-M4 (F) | frozen-build MIDI production | ended (s2 table) | 136 attempts across M0, M1+M1c, M2, M3, M4 | 136 (2 + 30 + 24 + 40 + 40) | P (run logs, out-repo backup) | n/a (production, no contrast) | P (attempt status codes) | U | high (failure classes, cost) | **B (final)** | B | methods (plan-limit and budget failure, W vs actual cost); L11-L13, MG-1128 | Also the F baseline of O (counts reused there, not re-classed) |
| M5a | plan16k first song at the 47.00 bound | stopped; refused at dry run, nothing sent (RUL §27) | 1 song | 1 dry run, 0 sends | P | n/a | n/a | n/a | low | **D (final)** | - | L12 (cap from the pilot, not W) | Superseded by M6a/M6b |
| M6a/M6b (plan16k) | plan limit 16000 on the frozen build | queued after T2 and the RR gap test (RUL §27) | 20 songs (brief 1 + briefs 2-20, seed 8) | not in the sources | P (mw7, mrun7 shas) | P (isolates the plan limit, §27) | P | U | high (MG-1128 limit) | B (prov.) | B | methods; descriptive only, no verdict (§60 U-5) | Never pooled with 8192 batches |

## 5. Counts (completed assessments only)

A row counts here only when its disposition is final (rule 5). Each experiment or line is counted once; E32's
registered entry is counted with the offline entries, and its line 2 with the post-RC1 lines; E44 the same way.

| Group | Rows | Final | A | B | C | D | Provisional (awaiting T6) | Not classed |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| RC1 offline entries | 42 | 6 | 0 | 0 | 0 | 6 | 36 | 0 |
| RC1 paid lines | 8 | 0 | 0 | 0 | 0 | 0 | 8 | 0 |
| Post-RC1, E32 lines 2-3, E44 line 2, MIDI lane | 12 | 5 | 1 | 1 | 2 | 1 | 5 | 2 |
| **All** | **62** | **11** | **1** | **1** | **2** | **7** | **49** | **2** |

Final rows: E31 D, E32 (frozen line) D, E43 D, E44 D (§69), E52 D, E63 D; T1 A, T2 C, E32 line 2 C, M0-M4 B, M5a D.

Every final D rests on a process fact fixed before or independently of any result (registered not_run dispositions,
a primary without a source on the build, a registered method guard, a runner timeout of record, a dry-run refusal). The final A, B and C rows rest
on completeness, design and provenance facts (method corrected and disclosed; production lane ended; a run closed
at its launched range; a corrected route), never on the direction of a result. No percentage of "usable" or
"publishable" work is given (DEF line 722; R19-09).

**Provisional rows by class** (listed so T6 can confirm or move each one; no totals):
- A (prov.): E02, E03, E06, E11, E17, E29, E50; RP-031 stage 2, R-3, R-4, R-5, R-6; T1b, RR.
- B (prov.): E01, E04, E05, E07, E08, E09, E13, E14, E15, E26, E34, E35, E36, E41, E42, E46, E47, E48, E49, E51,
  E58, E60, E64, E65; RP-031 stage 1, R-1; M6a/M6b.
- C (prov.): E10, E39, E56, E57, E59; R-2; O, O-min.
- Unknown-dimension cells: every queued entry has Prov U and Rep U until it runs; every row has Rep U except E32
  line 2 (P) and the rows where reproduction is not applicable.

**Change from b40.** b40 counted 28 A, 28 B, 4 C, 1 D over the rows it held (M5a and E44 line 2 have no b40 class) on its design-reuse scale, with
provisional rows inside the totals. This note counts only the 11 final rows, on DEF's evidence scale. The largest
shift is that most check, census and by-construction entries move from b40 A (reusable as is) to DEF B (technical or
methods result), and the entries whose primary is not estimable or not run (E31, E43, E44, E52, E63) are D here whatever
their design reuse.

## 6. Notes for the research lead

1. **Source of the definitions.** DEF is ChatGPT's 13.R3 text in steer.md on round8/integ, which research accepted in
   b29 §1 and 13.R4. If the owner wants different wording, only §1 of this note changes; the rule set in §1 was
   fixed before the rows.
2. **Rule 2 vs rule 3 on measurement entries.** E04, E05, E47, E48, E51 and E52 measure instruments with planted or
   labelled data. They are classed B ("measurement test"). If the lead prefers A for calibrated detector and checker
   accuracy, five provisional rows move; no final row changes.
3. **T1 as A (final).** Its analysis is complete and re-reported (§36, §40 N1). Its reuse limit is DEF's own: bench
   plans on seen tuning prompts, never a full-song effect. RR does not make it independent.
4. **T2 as C (final)** rests on §56 (24 of 96 planned rows, range set at launch) and on the unrecorded fields of §35.
   Neither depends on the §55 result.
5. **Open process facts that could move provisional rows:** E15 attempt 4; the six quiet-window entries; the E44-r2-analysis
   record (line 2 only; the registered E44 row is final); D1's command line (REG open 2); the 6.40 USD share-ring residue (§62); RR, O and M6 run records; the b81 retroactive truncation bound per paid line (MG-1141, RUL §70).

## 7. Could a separate technical or methods contribution later justify its own paper?

DEF's recommendation stands: one research programme, two study records and papers (RC1 internal, the new
prospective study), and "if an independently reproducible systems/methods contribution later justifies its own
paper, consider that as a separate explicit publication decision; no such decision now". No publication is started
or proposed here. Two candidates could meet that bar later; one could not:

1. **Outcome-blind governance of a paid, multi-key LLM experiment programme** (possible). Material: registration
   before outcome and dated rulings before reading (RUL §34, §35, §41); refused-before-any-token reruns as the same
   cell versus never resending uncertain requests (§31, §32); share-versus-ring cost reconciliation and its gap
   classes (§20.5, §62); guards that held (wrong_build and dirty_tree refusals, E52's method guard, dry-run W
   refusals, §27, §52); disclosed glimpses (§20, §38 §35 note, §53). All of it is B-type and independent of any
   musical result. Preconditions: X06 closeout, the reproduction legs, the open process facts of §6.5 closed, and
   the 6.40 USD residue reconciled or stated.
2. **Construct validity of symbolic-music metrics used as guards** (possible, conditional). Material: REG §3.1 and
   REV-12 (the key verdict passing C major on empty input, defaults scored as values, two different composites,
   gameable members), and the B/C entries built to test them (E09, E10, E41, E44, E59, E64, with E43 not run). It
   needs those entries to complete, an independent recomputation (NOPORT today covers one metric) and, for any
   quality claim, evidence beyond one listener (DEF risk list). Until then it is a limitations section, not a paper.
3. **The Newcombe method 8/10 label** (not a paper). It is a correction with goldens (RUL §36, §38 update, MG-1129),
   at most a short note inside a methods section.

The strongest single contribution remains the prospective controlled comparison of the typed tool-access policy on
real full songs (DEF), for which the rows above are design inputs, not data.

<!-- part-3-crosswalk.md -->
# B70 part 3: lesson -> requirement -> study crosswalk, 26 owner topics (refresh of b40 §6)

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. It refreshes the b40 §6 crosswalk (L01-L53)
against the 26 owner topics, one row each. Nothing was built, run, sent, committed or edited except this new file.
No holdout path was opened, listed or searched.
Update 2026-12-10 (EST): columns 7 and 8 now carry the lead's engineering values verbatim (lead, 12-10: engineering
input to steer 13.R4/13.R5, item 1), with the lead's corrections to T22, T23 and the §3 id map, and two code facts
(T02, T24) added in §3.
Revision b84 (12-10, after the b74 critique): column 7 of T02 and T24 now names MG-1141 and MG-1142 (allocated;
research acceptance b81 @ 375d33afd); column 9 is re-keyed to the part 4 design.

**Outcome-blind.** No RC1 registered-entry outcome, adherence value, rank, rate or interval is stated. Counts given are
process facts (plan status, stop reasons, row counts, failure codes) already stated as process in the sources. Where a
source holds an outcome, column 2 says **[slot]**. Post-RC1 exploratory lines (T1, T1b, T2, RR, O, O-min, plan16k, E32
lines 2-3) are cited by rulings number only. Rulings §55 was not read.

## 0. Sources and keys

- **RUL** = `rulings-2026-12-10.md` (§1-§63 @ ec61b93f8, §55 skipped; the b84 revision adds §4, §69-§71 @ 531a64398).
  **REG** = `rc1-disclosure-register.md` @ 77abdce13 (items 1-54, open list). **b40** = `agents-1210b/b40-reuse-and-crosswalk.md` @ 812556feb (L01-L53). **b46** = limitations draft @ d4f159ca3
  (items 1-30). **b47** = 400 USD study preregistration draft (400-T v2) @ eb3e521dd. **b54** = its blind red team @
  9dd0556c9 (B1-B2, M1-M10). **b63** = E31 Round 8 proposals P1-P3 @ 9865d17f1. **b6** = plan-token failures M0-M4 @
  7c01540bd (cited through b40 and RUL). **b81** = MG-1141/MG-1142 research acceptance @ 375d33afd.
- **S12** = steer12-* files in research-review-audit: **OPP** (`steer12-opp-01-09.md`, `-10-18.md`,
  `-19-27-and-sources.md`), **NI** (`steer12-new-ideas.md` ideas 1-13), **NP** (`steer12-new-idea-proposals.md`
  N1-N5, rev b), **RI** (`steer12-research-input.md` §0), **RA** (`steer12-reaper-automation.md`), **6R**
  (`steer12-6-research-input.md`). All S12 files are read as at research/paper eb3e521dd.
- **Next study** = the part 4 design (two arms, Q1-Q10, one ceiling), drafted in b75 v3; b47 section numbers are cited
  only where part 4 §11 keeps them.

## 1. Column rules

1. Source: the files and sections the row rests on.
2. Result and denominator: process facts only, with their denominator; **[slot]** where the figure is an outcome.
3. What it establishes: the process or code fact, nothing about quality.
4. What it does not establish.
5. Issue: the defect or gap, stated once.
6. Requirement: what must be true, written so it can be tested.
7. MG feature: where RUL or b40 cites an id and research had no open question, research's id stands (T01, T03, T09,
   T15, T16, T17); every other cell is the lead's value verbatim (lead, 12-10), an MG id or "PROPOSED: scope".
8. Acceptance test: the lead's value verbatim (lead, 12-10) in all 26 rows; research's evidence wording stays in
   column 10.
9. Relevance to the next study: where the part 4 design uses it, or "none".
10. Evidence of improvement needed: what record would show the fix worked, on dev, synthetic or planted inputs.

## 2. Crosswalk

| # | Topic | (1) Source | (2) Result and denominator | (3) Establishes | (4) Does not establish | (5) Issue | (6) Requirement | (7) MG | (8) Acceptance test | (9) Next-study relevance | (10) Evidence of improvement needed |
|---|---|---|---|---|---|---|---|---|---|---|---|
| T01 | Plan-token exhaustion | RUL §1, §1c, §27, §54.8; b6 §1, §8; b40 L11-L13; REG item 26 | MIDI lane M0-M4 (not evidence): 32 of 136 attempts stopped at exactly 8192 plan output tokens, 26 of 32 on five briefs; one stop class under two codes (`provider.max_tokens` 18, `response.truncated` 14). plan16k lines: RUL §1, §27 | `--max-tokens` also sets the run's cumulative output limit, so the plan limit cannot be raised alone (budget.cpp:174, :407-408); one provider stop is logged under two codes | That a higher limit makes better songs; anything about RC1 registered entries; any per-effort effect (all M0-M4 at effort high) | Plan limit tied to the cumulative limit; split failure codes; the per-song bound had to be raised mid-lane (RUL §27) | The plan limit is its own setting, separate from the cumulative limit; one failure code per stop class; the per-song bound derives from the plan limit (1.25 x longest completed plan, b40 §4) | MG-1128 | Mock A1-A4: plan limit set apart from role and session limits. A planted 8192 stop gives exactly 1 failure code and exactly 1 continuation, reserved before send. A reserve shortfall refuses with spy count 0. result.json carries `--plan-max-tokens` and the granted max_tokens per call. | part 4 §2 row 8 (3000 per request, identical in both arms); NE5' provider-side classifier; plan-token class fixed before the pilot | Mock run with a planted 8192-token plan: plan setting raised, cumulative limit unchanged, one code recorded; the dry-run W reported per song |
| T02 | Role-output truncation | REG item 10; NP rev b N3 (400-token role call); OPP-18, OPP-26 (AB 4096); RUL §20.5, §62 | 39 truncated role answers in the evidence lane (stage 2: 6, R-3: 5, R-4: 27, R-6: 1), each HTTP 200, `stop_reason` max_tokens, `response.truncated`, charged at reported usage; every listed brief ended rc 0, none resent | Truncated role answers occur inside completed briefs and are charged but booked unbilled by the ring; AB stage of the MG-642 harness has a fixed 4096 limit with 0 repairs | Whether truncation changed any song; the cause (reasoning use of the budget is inference, OPP-18) | Role and harness stages cut at fixed limits, with no completion check; truncation widens the share-ring gap | Every role and AB request records `stop_reason`, the limit used and a completion check; a truncated answer is refused or flagged, never parsed silently; harness AB stage versioned before any limit change | MG-1141 (allocated; research acceptance b81 @ 375d33afd): per-role truncated-fallback count and a song-level "all roles model-written" flag, no silent offline fallback. Also MG-1128 (per-role-loop outcome) and MG-1079 (album bible 4096, RV :3304); the MG-642 AB fixed 4096 / 0 repairs becomes a stated limit or flag. | A mock role reply with stop_reason max_tokens and non-empty text gives `role_fallbacks[{role,reason:"truncated"}]`=1 and `all_roles_model=false` in result.json; rc stays 0 (behaviour unchanged). With no truncation the field is empty and the bytes are otherwise identical. | A song with an offline fallback part is not qualified as model-written (RUL §70 item 4; part 4 Q10); per-window stop reasons recorded | Offline replay of the recorded truncated responses (NP N3 route b): each classified as truncated with zero silent parses |
| T03 | Tool-loop limits | RUL §20.7; REG items 1, 4; b40 L06, L14; NP rev b N5 (comparative_benchmark.cpp:576-583) | R-1: 63 of 90 cells completed on key 1 before the switch; cells end with `tool.loop_limit` at the registered `--tool-iterations 2` (count [slot]). Arm B per-protocol row not estimable (RUL §20.7) | A loop that ends on its limit ends the cell with no repair turn; at 2 iterations no arm B cell has a plan | Whether tools help at any limit; anything about T1/T1b (RUL §36, §27, §45) | The loop bound is not exposed on fullsong (b9 R8); no final turn without tools | A tool loop that reaches its bound gets one final turn without tools, counted inside N; the bound is a frozen, logged option on every route | MG-1101 | Mock never_ends with `--tool-turns 2 --final-turn on`: spy shows exactly 3 sends per attempt; send 3 has an empty tool list. A tool call in the final turn gives `tool.final_turn_invalid` and 0 further sends. A resume after a crash between final send and result does not resend. | part 4 §2 row 11 and §7: the MG-1101 final turn counts inside the request ceiling; engineering confirms `--tool-turns` (part 4 §6.4 item 4) | Recorded mock run: bound reached, final no-tool turn sent, N counted; loop_limit share on dev briefs reported per arm |
| T04 | Full-song failures | b40 L01-L10 (b9 R1-R16); RI §0 item 3; RUL §47 | Process: `fullsong --dry-run` ignored and sends; `--mock yes` builds the real adapter; `--preflight` probes only on the exact value "yes"; no full-song run in any RC1 line (RUL §47) | The fullsong route has no safe no-send path, no per-song cap, no brief input and no kept .mid | Any full-song quality or failure rate | Unsafe or silent options on a paid route; exit 0 does not mean a whole song | Every no-send flag strict-valued and fail-closed; per-song cap and worst case W; brief input; settings line and kept .mid; acceptance oracle defines "whole song" | MG-1078 (mock and dry run, done on integ-next), MG-1079, MG-1127, MG-1133, MG-1134. **GAP**: NE5' acceptance oracle, PROPOSED: an independent "whole song" verdict from the kept SMF. | `--mock`/`--dry-run`: spy 0. An unknown or conflicting option gives rc 2 and nothing sent. Every song's .mid sha256 equals result.json. NE5': planted missing-window, out-of-window-note and empty-track songs FAIL, controls PASS, with no product code linked. | b47 10.1 blocking rows (MG-1078, MG-1079, FS-A..FS-D, NE5') | No-send tests with every bad flag value refused before dispatch (wire log empty); mock fullsong on dev briefs writes .mid and settings line |
| T05 | Repair limits | NP N5 rev b; REG item 4 note; b54 B2; RUL §54.4 | Bench field `repairs` counts extra attempts after the first; RC1 bench recount by repair turn is [slot]; the product limit is one repair turn | Harness acceptance and product-limit acceptance are different quantities; `accepted` is a refinement count, not plan acceptance | How many plans pass within one repair (outcome) | Harness can accept at 2+ repairs while the product stops at 1; b47 route behaviour after a window exhausts repairs is unstated (b54 B2) | Reports split acceptance at 0, 1, 2+ repairs; the route's behaviour after repairs are exhausted is stated and frozen (continue or halt) | Harness bound FSW :310 (repairs 0..4), MG-682 (pass). **GAP**, PROPOSED (fold into MG-1134): per-window `accepted_at` {0,1,2,never} and a frozen post-exhaustion rule (today: quarantine and continue, FSW :417). | Four planted mock windows accepted at 0, 1, 2 and never give counts 1/1/1/1. The "never" window is listed as quarantined, and the song finishes with the rule printed in result.json. | Direct: Q1 ceiling stop and the exhausted-repair rule (part 4 §5, §2 row 7; b75 v3 E11); b54 B2 | NE7 planted failing window: route continues (or halts) as frozen; recount script reads committed records by sha256 |
| T06 | Native repair | NI idea 2; REG E50 caveat (mechanical scripted repairer) | No RC1 line used native repair as an arm; E50 scores a mechanical scripted repairer, never a model ([slot] for its outcome) | Hard violations (range, lock, meter, strong-beat chord tone) are repairable by rule in principle | That native repair fixes recorded failures, or that it keeps intent | No deterministic repair step runs before an LLM repair turn | A native repair step for hard violations only, never inside locks, refusing when no lock-safe repair exists; reported apart from model repair | **GAP** (no owner). PROPOSED: deterministic native repair of hard violations only (pitch range, onset outside the window, meter overflow, locked notes refused through MG-1057), run before any LLM repair turn and reported apart. Off by default. | Planted corpus of k cases per class: each is repaired by the minimal move or refused with a code. Lock cases change 0 notes. `native_repairs` is counted apart from `repair_turns`. Option off gives byte-identical output and 0 extra sends. | None in b47 (would change arms); candidate for a later study on the N3 failure corpus | Offline on the replay corpus: share fixed by native only, by one LLM turn, by both; count of changes outside the fault = 0 on planted cases |
| T07 | Tool selection | REG top caveat 4 (TOOLS, SEED7); OPP-10; OPP-16; b47 2.4 | "Tools" in RC1 means offered, not used; claude-tools has seed 7 only (REG). Stage-1 largest-cell costs A 0.165, B 0.120 USD (OPP-16, process) | Tool use per call is not a registered measure; role steps cap staged proposals at 4 | Which tool was chosen or whether it helped | No record of which tools were called per window; cap hides a fifth proposal silently | Per-window tool-call log (name, count, accepted proposals); the tool set is frozen per arm and `metrics_catalog` not offered; cap refusals shown | MG-361/MG-611 (pass, role sets), MG-1133 (fixed subset per arm). FS-D (metrics_catalog off, P+) is **unallocated**. **GAP**, PROPOSED (fold into MG-1134): per-window tool-call log. | Mock run: result.json lists per window each tool name and call count, plus accepted proposals. The `orch.songtool.limit` refusals (role_tool_session.cpp `stage`) are counted, never silent. The offered tool list hash equals the frozen arm list. | part 4 §6 route-native tool set; FS-D strict removal of `metrics_catalog` and `evaluate_*`; tool calls per arm descriptive (part 4 §10 item 12) | Mock run log lists every tool call per window; planted fifth proposal produces a visible refusal |
| T08 | Claude + Qwen | NP N4 rev b; NI idea 12; b47 10.1 (NE7 on local Qwen); CLAUDE.md offline rule | No RC1 line ran local Qwen; bench takes `--provider local` through the same `generateRealArm` path (code fact) | A matched Claude vs Qwen comparison is possible cell for cell on P001-P030 | Any Qwen validity or cost result | Model build, quantisation and LM Studio version are not recorded by default; effort may not be honoured locally | Local runs record model id, quantisation, file sha256 and LM Studio version; declared settings not honoured are logged as declared, not assumed equal | MG-178 (pass), MG-1134 (local Qwen qualification). **GAP**, PROPOSED (fold into MG-1134): record the local model id, quantisation, file hash where the server exposes it, and LM Studio version. Declared-but-unapplied settings (effort) are logged as such. | Loopback fixture server: the fields are present, or "unavailable" with a reason. `--effort low` on local is logged `declared_not_applied`. Spy: 0 non-loopback connects. | NE7 qualification on local Qwen for both arms; no Qwen arm in the study; P vs P+ side table on local Qwen (part 4 §8) | 2-cell local timing pilot with full model identity in the record; loopback-only wire log |
| T09 | Cost / tokens | RUL §20.5, §31(c), §34 G5, §62; REG items 10, 38; b46 item 24; b54 1.4, M4 | Stage 1 share rise equals wire sum (9.235848 USD); shares minus ring 12.573516, of which ~4.20 = 22 zero-token T2 refusals and ~6.40 unreconciled (RUL §62) | Booked worst cases differ from billed cost; ring spent understates billing; the credit gate must use the share | Cost per good song | Unreconciled gap; cache tokens and budget-token counter not recorded (RUL §35) | Cost reported from wire logs with booked beside; every gap reconciled per send; cache and budget tokens recorded | MG-1128 (observability, RUL §35) | On a mock wire log, the sum of per-send cost equals the run total within 1e-6 USD. Cache-read/create tokens and the budget.tokens refusal counter are present. Booked worst case and billed are reported side by side. | part 4 §7 all-attempt counting from wire logs; §8 funding 40/300/60 (b47 3.6 replaced) | Reconciliation per send with gap 0 or each residue listed; planted run with cache hits shows cache tokens |
| T10 | Reservation safety | RUL §24, §52, §61, §63; b40 L19; REG items 9, 11 | Two pre-stage-1 holds untraceable to a request; RR-1 whole-bench dry run W 405.225980 vs room 280.628522 refused (rc 3, nothing sent); O cap priority amended (RUL §61) | The dry-run gate refuses correctly; holds without a request id cannot be audited; the real send has no run-level check | That caps are tight; account balance (ledger caps are not balances) | No per-request reservation journal; worst-case forms that can never hold (RUL §61) | Per-request reservation journal tying every hold to a request id; run-level and per-request caps both enforced on the real send | MG-1079 (durable reserve, share cap), MG-1101 (final turn reserved), MG-1127 (`--song-cap-usd`). PB-36 per-request reservation journal is **GAP**, PROPOSED (fold into MG-1079b or new id). | A planted crash between reserve and send leaves a journal row with the request id, and resume settles or releases it. 0 holds without a request id. Run cap and song cap both refuse before send (spy 0). | one equal ceiling (part 4 §2 row 13); 60 USD protected contingency (part 4 §8) | Mocked in-flight failure shows a journal entry with request id and amount; hold released or charged to it |
| T11 | Refusal / recovery | RUL §4, §20.6, §23, §31, §32, §56; b40 L15-L18, L24; CLAUDE.md "Paid key switching"; REG items 28-30 | rc 3 cells by plan status: 1 proposed, 17 refused (RUL §23); R-4 C-low 11/30 plan refused (rc 3; ruled in RUL §4 as a descriptive per-effort refusal rate, not a test; process classification RUL §57 F2); T2 rows 3-24 refused for credit before any token, rerun as attempt 2 | Refusal classes need a frozen rule; key-switch matcher missed a credit refusal; empty spend read ended a driver | Any effect estimate | Classification rules set mid-lane; driver continued row by row on a dead key | Provider-side classifier frozen before the pilot; the driver stops at the first spend refusal and reruns the same cell on the next key; empty read stops, never ends | MG-1079 (no resend), MG-1092 (fault map), key-switch rule (CLAUDE.md). NE6' / PB-37 driver is **GAP**, PROPOSED: order file, triple driver, stop at the first spend refusal, same-cell rerun on the next key. | A mocked 400 "credit balance is too low" stops the driver: 0 later rows on the dead key, the same cell reruns as attempt 2 on the next key, and the attempt-1 log is kept byte-identical. An empty spend read stops the driver; it does not end the run. | b47 5.7 rerun-once rule; NE6' triple driver; b54 M7 (timeouts caused by model behaviour) | Mocked-400 credit refusal test: driver stops, same cell rerun on next key, attempt-1 log kept |
| T12 | Constraints | REG top caveats 1, 6 (KEY, DEF); OPP-27; RUL §21 (a7); E29, E41, E59 (REG rows) | Process/code facts only; entry outcomes [slot] | The key verdict passes C major on empty input; known defaults (energy_arc_fit 0.5 etc.) read as values; controls may not change notes | Whether constraints are met in RC1 songs | Constraint checks score defaults and empty input as satisfied | Every constraint check returns undefined on missing input, never a default; each control has a test that it changes the notes | MG-1054 (actual-event checks, key metadata trap), MG-1105 (undefined instead of defaults: energy_arc_fit 0.5, role_separation 1.0) | Planted empty and flat inputs give `undefined` with a reason (never C major or 0.5). Each user control has a test showing it changes the notes. | guards descriptive only, outside Q1-Q10 (part 4 §5; b47 4.3/4.5 replaced); NR2' guard source | Planted empty and flat inputs give undefined; per-control note-change tests pass on dev fixtures |
| T13 | Actual-note adherence | OPP-27 (edit.cpp:139); REG MODE row; NI idea 4; E29 KEY caveat | D minor declared, raised third realised in plan-to-MGL (FB-028, A1/A2 at P001, seed 2026; process/code fact); adherence values [slot] | Key and chords can be copied from metadata, so a check that reads metadata can pass while notes differ | Adherence rates | Adherence measured on the plan or metadata, not the notes | Adherence is computed from realised notes by a check independent of the declared fields; disagreements are reported | MG-1054, MG-1056 (hooks on actual notes), MG-1108 (declared mode in plan-to-MGL), MG-1049 (independent key finder) | A planted song declaring D minor that sounds F# above F gives a finding. The independent theory oracle agrees on dev fixtures. | Q5-Q8 computed from the exported notes by the independent oracle (part 4 §5) | Planted song with declared vs sounded mismatch is flagged; independent oracle agrees on dev fixtures |
| T14 | Metadata vs content | REG CW-SMF, FMT rows; b46 items 8-9; NI idea 4 | SMF export drops chord map, motifs, planned energy and roles; C_W renormalises over known weights on the SMF route | Native and imported scores are different quantities | Which songs are affected | Metrics read the plan or metadata rather than the notes; renormalisation hides missing members | Metrics state their input (notes vs metadata); missing members give undefined, not a renormalised value | MG-1105, MG-1104, MG-1054; export side see T23 | The same song scored native and via SMF reimport gives identical note-based metrics. Plan-only metrics carry `input: metadata`. | the endpoint reads the exported .mid only (part 4 §5) | Same song scored native and via SMF gives identical note-based metrics; plan-only metrics marked |
| T15 | Metric validity | OPP-08; REG §4 top caveats 3, 5, 6; b46 item 8; RUL §23 (MG-1102/1103) | Process: two different "composites" (C_F vs C_W); E41 accent_alignment relation wrong before the run; trivial material scores high (struck chord 0.80, arpeggio loop 0.75 on constructed fixtures) | Several metrics are inflatable or misdefined on constructed inputs | That any metric tracks quality (none validated against listeners) | Optimising on unvalidated metrics | Each metric used as a guard has independent planted contrasts (controls N1-N4, P1-P3) and a planted gaming case before use | MG-1102, MG-1103 (RUL §23) | Research's predeclared expected values match for every control. The planted struck-chord and arpeggio gaming cases are flagged. | guards descriptive only, never a quality score or an endpoint component (part 4 §5); NR2' | Planted contrasts move each guard in the declared direction; gaming case caught |
| T16 | Statistical oracles | RUL §18, §21, §36, §38, §40; b40 L26-L32; REG item 35, open 9; RI §0 item 4 | Method 8 computed under the method-10 label in repo code and the Round 8 oracle; no RC1 registered entry calls it (paired binaries use exact McNemar); T1 re-reported (RUL §36, §40 N1; value [slot]) | A shared derivation in oracle and product cannot catch a shared error | That other methods are correct | Oracle not independent; interval level untested; `tost_paired` lacks exact HL; method minimum vs n unchecked | Independent goldens from primary tables (Newcombe 1998 Tables II-III), one row where methods 8 and 10 differ; level a tested parameter; method minimum checked against n before sealing | MG-1129; MG-1048 (PD-01); MG-1083j/k; MG-903/721 (b40 L30) | Goldens from Newcombe Tables II-III, including at least one row where methods 8 and 10 differ. Level is a parameter: a planted 0.90 vs 0.95 test. The validated minimum n is checked against n. | analysis blocked until MG-1129 (part 4 §9); method minimums (L29) | Goldens pass with a planted 8-vs-10 row; planted 0.90 level test; refusal when n < minimum |
| T17 | Scoped regeneration | OPP-02, OPP-11, OPP-24; RUL §21 (a7, MG-1059 FR-009) | Code facts: regenerateRegion falls back to a role default (edit.cpp:144), writes tracks in sequence, no overlap check between kept and new notes; callers commit only on success | The edit is transactional at caller level; strategy choice is logged but not shown | That scoped edits keep the rest of the song intact (S / W / S-nolock untested) | Hidden strategy replacement; retained/new overlaps; cut durations at region end hide boundary effects | Unknown or retired engine refused, sentinels get the role default with origin reported; overlap check between kept and fresh notes; region-join diagnostics | MG-1059 (RUL §21) | Locks outside scope keep identical note tuples. A retired engine is refused with a code (edit.cpp:144 replacement fixed). Undo restores the exact revision hash. The kept/new overlap check catches a planted crossing note. | Separate study (OPP-24, study400-exploratory-design rev c); no brief reuse from RC1 | Planted region edits: no overlaps, origin reported, untouched bars byte-identical |
| T18 | Locks | RUL §23 (MG-1102 lock/edit-cost oracle, goldens G01-G21); OPP-10 (:103 prompt line only); OPP-24 | Code facts: role-tool lock text is a prompt line, not an enforcement point; workspace lock marks exist (service.cpp:96-111) | Lock enforcement sits in the workspace, not in the role prompt | That locks held in any RC1 song | A reader could take the prompt line as a guard; scope verdicts need a named product component (RUL §23) | Every mutation path checks locks in code; N_base, N_scope and scope verdicts computed by a named product component | MG-1102, MG-1130 (product computes N_base/N_scope, S11-8), MG-1132, MG-1057; passed MG-443/655/829 | Goldens G01-G21 pass on oracle and product. `--perturb` mutations are caught. Every mutation path refuses a locked-note edit in code (not a prompt line). | Lock oracle used by the S / W / S-nolock study, not b47 | Goldens G01-G21 pass; planted locked-note edit refused on GUI, CLI and MCP |
| T19 | Structure | NI idea 4 (declared vs realised form); REG item 49 (O form guard); RUL §54.7; b46 item 11 | Process: form guard rules fixed from brief texts before O; section count taken from `final.sections` | Declared form is recorded; realised repetition is not checked | That labelled sections repeat their material; anything about whole-song form from listening (45 s excerpts) | Declared form vs realised form not audited | A bar-level self-similarity audit from actual notes: same-label sections more similar than different-label ones, measure and thresholds predeclared | **GAP** (no owner). PROPOSED (new id; analysis side, F13 writer of structure_adherence.cpp after MG-1054): realised-form audit from notes. A bar-level self-similarity check that same-label sections are more similar than different-label ones, with the measure and threshold predeclared. MG-1066/1067 generate form; they do not audit it. | Planted repeated vs non-repeated chorus SMFs are classified correctly. Fewer than 2 same-label sections gives `undefined`. Exported vs native gives the same verdict. | Q5 length and Q7 section coverage from the declared form (part 4 §5) | Planted songs with repeated vs non-repeated choruses classified correctly |
| T20 | Motif | OPP-15; REG CW-SMF (motifs dropped by SMF) | Code facts: motif_transforms.cpp and motif_lane.cpp exist; motifs not written to SMF | Motif data are plan-side and lost on export | That motifs recur or develop in output songs | Motif recurrence metrics inflatable (phrase_development, MG-287); no measure from notes | Motif recurrence measured from notes after export; owner listening only, no promotion on a motif metric | MG-1070, MG-1071 (motif identity, `figureFromNotes`, imported motif), MG-1062 (motif continuity). Recurrence measured from exported notes is a **GAP**, PROPOSED (fold into MG-1071 or new id). | A planted hook-to-song SMF: recurrence is detected from reimported notes alone (motif metadata stripped). The MG-287 phrase_development inflation case is flagged. | None in b47 | Planted hook-to-song fixtures: recurrence detected from notes alone, inflation case caught |
| T21 | Album coherence | RUL §42, §46, §49, §53 K5; b63 P1-P3; b40 L38-L41; b46 items 6, 15, 16 | E31: primary has no source (`album links` missing); B = C by construction; `auto log` cannot address an album run (script fault, known before the freeze); `meanOr0` writes 0 for no values. C18-R2 not evaluated in RC1 | No RC1 route measures album coherence; readiness did not run every arm end to end | Anything about album coherence | Missing command; arms equal by construction; false zeros | `studio auto log` addresses an album run (product id, own test); E31 v2 reads A's log through it; empty means are null, never 0 | MG-1111 (E32 album route). RUL §49's two ids are **unallocated**, PROPOSED: `studio auto log` addresses an `auto album` run id; `meanOr0` empty means become null. | `auto album` then `auto log <id>` returns the record (today it cannot). An empty set gives null, never 0. Arms that are equal by construction are refused at readiness. | b47 10.2 L39/L40 readiness rules; NR1' independent grid briefs | P1 test: album run log read by run id; P3: empty arm gives null; NE7-style end-to-end run of every arm non-null |
| T22 | Groove | OPP-13; RUL §54.6 (tempo tolerance) | Code facts: every groove algorithm works on one note list; `gv_swing_curve` ramps from 0 | Two roles grooved separately move independently | That kick and bass lock in any song | No cross-role groove guide; humanize can undo alignment | Kick-onset guide passed to the bass operation, post-groove alignment check; byte-identity of every strategy without the guide | MG-1063 (rhythm guide, kick/bass accent relation, guided bass as a new operation version), MG-1064, MG-1065. Research's "no owner" is not accurate. Add a post-humanize alignment check to MG-1063's acceptance (spec amendment). | Planted pop slice: kick-bass onset alignment at or above a predeclared value after groove and humanize. Every strategy without the guide is byte-identical. | None in b47 | Planted pop slice: alignment check passes after groove and humanize; byte-identical outputs without the guide |
| T23 | SMF export | REG FMT, CW-SMF rows; OPP-04; RUL §23 (PL-05, `round_trip_ok` split); RA §1 | Process: overlaps resolved, velocity clamped, modal key approximated, roles inferred from program; SMF v3 never imported into REAPER | Export is lossy in known ways and reports some of them | That exports open correctly in a DAW today | Format loss and round-trip equality are not separated | `round_trip_ok` split into `reimport_equal` and a loss list; export report lists every drop; independent SMF reader compares | MG-1037..1041 (oracle contract, overlap/program rule, tempo map, section clips, repeat-export byte identity), MG-1130 (`round_trip_ok` naming), MG-861 (pass, independent reader). Export loss list is **GAP**, PROPOSED (fold into MG-1040/1041 or new id). | A planted song with each lossy element (chord map, motifs, planned energy, roles, clamped velocity, resolved overlap) lists each in the export report with counts. The independent reader matches `studio smf dump` on dev exports. | Q2 one export per song with its sha256 (part 4 §5); kept .mid (FS-C); song keeping in MidiGenesis-out | Independent reader matches `smf dump` on dev exports; planted overlap shows in the loss list |
| T24 | DAW | RA §1-§4; RI §0 items 1-2; b46 item 29; owner "no manual steps in Ableton" | Process: no DAW use tested in RC1; `governance.daw_reaper_reports` and `governance.daw_ableton_reports` pass vacuously with no local evidence | REAPER import route exists (MG-865 owner tool), no edit or export | Any DAW claim, Live or REAPER, for current SMF v3 | Vacuous PASS (`daw_reaper_reports`, `daw_ableton_reports`); manual import dialog; no scripted edit | A DAW test with no evidence reports not_run or skip; automated REAPER import, scripted edit, export and reimport compared by the independent parser (four files) | MG-865 (pass), MG-1088..1091, round8 amendment 001 (no manual DAW). MG-1142 (allocated; exit 77 skip, research acceptance b81 @ 375d33afd), including `governance.daw_ableton_reports` (same defect, b81 §1.3, §3.3). MG-1090's scope still says "host export or owner step" and must be read under amendment 001. | With no evidence folder the test reports `not_run` (CTest skip), never PASS. A scripted REAPER import, edit, export and reimport is compared by the independent parser with 0 manual steps. | None in b47 | Scripted REAPER round trip on dev SMFs with zero manual steps; test reports not_run without evidence |
| T25 | Reproduction | b46 item 27; OPP-19; REG X3; deviations items 38-40 (via OPP-19) | Process: one Windows host; step W recomputes on the same host with the same binaries; WSL and macOS legs [slot]/pending | Same-host recomputation checks repeatability only | Independent reproduction | Same-host legs could be mislabelled; not_run entries could be reported as reproduced | Every leg labelled by host independence; not_run entries reported "not reproduced"; ucrtbase version recorded | MG-1012 (byte-equal release manifest), MG-954/MG-907 (pass), MG-1094 (platform matrix), Track B / EBR-007. Leg labels are **GAP**, PROPOSED (fold into `mg_evidence reproduce`, new id): each leg labelled {same-host recompute, independent-host same-commit, patched, not_run}, plus the ucrtbase version. | A planted ladder with one not_run leg and one patched leg gives labels exactly. not_run is never "reproduced"; patched is never "same-commit". | b47 8-9 data and song keeping; no reproduction leg in the study | Ladder report with per-leg labels and tolerances on stored outputs |
| T26 | Provenance | REG runner-binary addendum, items 17, 23, 40; RUL §23 (D1 overwrite), §51, §56, §62; b40 L22, L25, L45-L47 | Process: no per-invocation binary hash in stages 1-2 (bin-root re-hash at block end); D1 rank attempts overwritten; bundle over 100 MB unpushed ~7.7 h; T2 24 of 96 planned rows (range set at launch); driver pins replaced after protocols froze | What ran is identified by bin-root bytes and pinned driver hashes | Byte reproducibility of the build | Overwrites, unpinned driver changes, unstored bundles, batch "complete" without row count | Per-invocation binary hash; each attempt in its own folder; drivers pinned by sha256 with dated amendments; bundles split with sha256 sidecar; batch reports state planned vs run rows | MG-1044 (attempt lineage, per-attempt folders, replay), MG-645 (pass), MG-1051, MG-1134 (settings line). Per-invocation binary hash is **GAP**, PROPOSED (fold into MG-1044/1134). Driver pinning is NE6'. | result.json `binary_sha256` equals the hash of the running file. Attempt 2 writes a new folder and attempt 1's bytes are unchanged. The driver refuses to run if its sha256 differs from the protocol's. | b47 10.2 L22 pin table; L47 operator-field-only log; b54 M9-M10 | Pin table filled and verified at freeze; planted re-run writes a new folder; row-count check before reading |

## 3. Notes for the lead

**MG ids named only in S12 (checked by the lead, 12-10; all exist as allocations on round8/integ and in
round8-plan.md):** MG-1079 for truncation (OPP-18, OPP-26; T02): **corrected** - MG-1079's truncation item is the
album bible 4096 (RV :3304), not the MG-642 AB 4096; MG-1057, MG-1060..1062 for scoped edits (OPP-02, OPP-11; T17):
**corrected** - MG-1062 is motif continuity and fair two-arm comparison, the region join is MG-1061; MG-1063..1068
(OPP-13, OPP-15; T20, T22): **corrected** - MG-1063..1065 are groove (F18), MG-1066/1067 song-from-source (F17),
MG-1068 recipes (F19-a), neither groove nor motif; motif is MG-1070/1071 (F16); MG-1037..1041,
MG-1088..1091 for SMF and DAW (OPP-04, RA; T23, T24); MG-1090 scripted DAW edit (RA); MG-1080 payload minimisation and
MG-1031 redaction (OPP-10, OPP-17); MG-1104..1108 for planted gaming, undefined vs renormalised, independent composite
port, one melody line and metadata vs note key (OPP-08, OPP-27; T13-T15); MG-1109, MG-1110 for the scoped study and
brief overlap audit (OPP-24; T17); MG-1094 platform matrix (OPP-25; T25).

**T23 correction (lead, 12-10).** T23 is not linked to MG-1102/1103 PL-05. PL-05 is a reader disagreement (bytes after
End-of-Track in G17 refused by the oracle, ignored by the product reader); the `round_trip_ok` split lands in MG-1130
(S11-8); neither reports export losses. The export loss list has no owner; one is proposed (fold into MG-1040/1041 or a
new id).

**T22 correction (lead, 12-10).** Groove has an owner: MG-1063 (with MG-1064, MG-1065); a post-humanize alignment check
is added to MG-1063's acceptance as a spec amendment.

**Fact T24 (lead, 12-10).** `governance.daw_reaper_reports` prints "daw_reaper_reports: OK" and returns 0 when the
evidence folder is missing (tools/repo_check/checks/daw_reports.cpp:529-535; registered in
tests/repo_check/batches/r6-280.cmake:24-26 with a PASS regex on that line), so it passes vacuously. Fix: report
not_run with a dedicated skip code (`SKIP_RETURN_CODE`), keeping "no run directories" a failure. Now MG-1142 (b81 @
375d33afd: exit 77 skip), with `governance.daw_ableton_reports` (daw_reports.cpp:772-777), which has the same defect.

**Fact T02 (lead, 12-10).** src/orchestration/role.cpp:422 refuses a role reply that stopped at max_tokens, and the
specialist then falls back to offline silently at run level (specialist_util.cpp:161-163); the song still ends rc 0, and
no completion check counts it. Now MG-1141 (b81 @ 375d33afd): a per-role truncated-fallback count in result.json plus a song-level "all
roles model-written" flag. RUL §70 makes the fallback a measurement limit for the paid lines.

**Requirements with no owner yet (lead, 12-10).** Whole topics with no MG id: T06 native repair and T19 structure
(each PROPOSED as a new id). Sub-requirements with no contract, each PROPOSED as a fold or a new id: T04 NE5' acceptance oracle; T05 accepted-at split and
post-exhaustion rule; T07 per-window tool-call log; T08 local model identity; T10 per-request reservation journal;
T11 NE6' driver; T20 recurrence from exported notes; T21 the two RUL §49 ids; T23 export loss list; T25 leg labels; T26 per-invocation binary hash. Also unallocated for the study: FS-B+, FS-D (P+
variant), NE7 (mostly MG-1134). T22 groove (MG-1063) and T20 motif (MG-1070/1071, MG-1062) now have owners, and so do
the T02 fallback flag (MG-1141) and the T24 vacuous pass (MG-1142).

**Changes since b40 §6:** RUL §46/§49 and b63 give T21 its requirement (two new ids, unallocated); RUL §56 adds the
planned-vs-run row-count lesson to the L22 group (T26); RUL §52 and §61 add whole-run vs per-request cap facts (T10);
RUL §54.3 adds validator pass and lock violations to MG-1128's observability list (T09, T18); RUL §62 states the
share-ring residue (T09); b54 B1/B2 make cap and repair-exhaustion rules blockers for the next study (T05, T10).

**Counts:** 26 rows. Column 7: research's RUL/b40 id kept in 6 rows (T01, T03, T09, T15, T16, T17); the lead's value
filled 20 cells (the 15 former [lead] rows plus T04, T11, T18, T21 and T23, which held a partial [lead]). Column 8: the
lead's value in all 26. No [lead] cell remains. Column 2 holds [slot] in 7 rows (T03, T05, T06, T12, T13, T16, T25); no RC1 outcome value appears anywhere. In the b84 revision T02 and T24 carry the allocated ids MG-1141 and MG-1142.

<!-- part-4-study400-verdict.md -->
# B70 part 4: critical verdict on the 400 USD study design

Date: 2026-12-10 (EST). Doc-only research agent for the research lead. Nothing was built, run, sent, sealed, committed or
spent. No existing file was edited. No RC1 outcome, adherence value or study output was read or is stated here. Every
number below is a planning value, a code constant, a published golden row or a simulation on assumed parameters.

Inputs read as they stand: `b19-study400-design-v2.md`, `b15-redteam-study400-design.md`, `b47-study400-prereg-draft.md`
**revision 2** (eb3e521dd, answers all 25 b54 findings), `b54-prereg-redteam.md`, `b42-owner-decision-packet.md`
decision 1 (and 6, 7, 9, 11 where they bear on it), `b29-13r3-research-response.md`, `study400-exploratory-design.md`
and `study400-funding-triggers.md` (read-only, headings and money sections). The owner's question and the 40/300/60
split are from steer.md 13.R3 sections 3B and 4 at `origin/round8/integ`. Code is cited at `3190b5597` (the
2026-12-09 freeze-candidate merge) as `path:line`; `rv:` = `tests/tools/real_validation.cpp`, `fsw:` =
`src/orchestration/full_song_workflow.cpp`.

Short form of the verdict: b47 rev 2 is a careful, internally consistent protocol for a **different question** than
the owner's. It measures in-attempt window validity inside a reference-edit route. The owner asked about the
probability of delivering complete, independently qualified songs under equal maximum resources. Where the two
differ, the owner's question should govern, and several b47 sections must be replaced, not patched (section 11 lists
them). One code fact also breaks b19/b47 as written: with `--rich-tools no`, arm T does not get the six tools they name
(section 6.3).

Relation to b75 (revision b84, 12-10): `b75-study400-design-v3.md` (9af7b329b) is the detailed design draft that follows
this part (its section 11 list of replaced and carried b47 sections). This part states research's position; v3 is its
working protocol text and is corrected to this part where they differ, unless the lead rules otherwise after the b82
red team of v3, which is pending. Neither this part nor v3 has yet had an independent red team that has been
dispositioned (L8). The planned v4 is `b87-study400-design-v4.md`.

---

## 1. (a) The owner's question versus b19's window-acceptance share

Owner (13.R3 3B, quoted there): "On fresh original full-song briefs, does access to a fixed set of typed musical tools
increase the probability of delivering independently qualified MIDI under equal maximum resources versus the same
plan-only workflow?"

b19/b47 primary: Y = A1 / R, the share of reached eight-bar windows accepted on their first attempt, T vs P+, paired t.

| Criterion | Owner's question (binary qualified complete song) | b19/b47 Y (first-attempt window share) |
|---|---|---|
| Decision relevance | Direct: what a user gets at the end, at a stated ceiling. | Indirect: a process rate inside one attempt. A song can score Y = 0.5 and still be fully qualified after repairs, or Y = 0.9 and fail on one empty track. |
| Construct independence | Strong if the qualifier is an independent oracle on the exported MIDI (section 5). | Weak. "Accepted" is the product's own `ingestRoleResultJson` (fsw:412), the same function T's `window_check_draft` calls (rv:1859) and P+ receives as feedback. Y largely measures how well a model uses the grader's own messages. b19 handled F1 by making P+ share the grader, which removes the bias in T vs P+ but leaves Y a grader-compliance rate. |
| Resources | "Equal maximum resources" is part of the estimand: cap stops count as failures and are the honest cost of tools. | b47 rev 2 now sets **per-arm caps C_a** (6.2), which is the opposite of "equal maximum". b54 B1 was right that one cap set from T's pilot maximum is arm-differential; the owner's framing answers it differently: set one ceiling for all arms, high enough to be realistic, and score a stop as a failure. |
| Statistical power | Lower per song (binary). Needs larger n (section 9). | Higher per song (a share out of 16). That is its real advantage. |
| Floor and ceiling risk | Real (b15 F3), but far smaller at F16 (16 windows, repairs 2) than at 140 windows; testable on the pilot's pooled pass share without sign. | Lower, but first-attempt acceptance can sit at a ceiling for P+ and T too. |
| Interpretability of a null | "No detectable change in deliverable rate at this n" is a usable answer. | "No detectable change in first-attempt grader compliance" says little about songs. |

Verdict on (a): the owner's question is the **stronger** question for validity and decision value, and **weaker** only
in statistical efficiency. Efficiency is bought with n and a simpler design (two arms), not by changing the question.

Alternatives, in order of preference:
1. **Primary: binary independently qualified complete song** (section 5), paired by brief, Newcombe method 10.
2. **Key secondary: qualified songs per booked USD** per arm (yield at the equal ceiling); descriptive interval or
   none, as the label allows.
3. **Mechanism secondary (descriptive): b47's Y and A1/16**, kept because they explain a primary difference, never
   cited as the answer.
4. Ordinal "number of failed qualification components" per song (0..k), paired, as a sensitivity that recovers some
   power without a weighted quality score.
5. Rejected as primary: a weighted metric composite, an LLM judge, owner listening (no-participant rule; O4-style
   appendix only).

## 2. (b) A strong plan-only baseline: every resource to match

13.R3 asks for "no crippled baseline". Each row below must be equal across arms, stated in the command list and
hash-checked, or its inequality must be the named treatment.

| # | Resource | Rule for P (strong baseline) and T |
|---|---|---|
| 1 | Model, provider, exact model id, effort, sampling (provider default temperature), thinking budget | identical |
| 2 | System text and brief facts (key, tempo, meter, form, sections, roles, MGL/result schema, rules) | byte-identical apart from the tool list and one quoted tool sentence (b47 2.3 matched-request rule) |
| 3 | Base song facts | P gets the facts T could read at window start, inlined as text (the `score_summary` content at least). b42 decision 7 option A (`--context none`) leaves P blind to the song T can read; that is a crippled baseline under 13.R3. Recommend `chords` or a summary inline for all arms. |
| 4 | Initial state | identical empty song (section 3); no reference notes |
| 5 | Validator diagnostics | identical messages between attempts in both arms (full issue text, not codes for one arm and text for the other) |
| 6 | Revision opportunities inside an attempt | P may revise across the same request ceiling N as T (b47's P+ shape), with no forced wasted calls |
| 7 | Repairs after a failed attempt | identical count (2, the b47 F16 value; 13.R3 says at most one and the product limit is one repair turn, part 3 T05; open, part 11 D10) |
| 8 | Max output tokens per request | identical (3000) |
| 9 | Cumulative generated-token ceiling per song | identical |
| 10 | Cumulative input-token ceiling per song (tool definitions and tool results count) | identical |
| 11 | Provider request ceiling per window and per song (tool turns and the MG-1101 final turn count) | identical |
| 12 | Wall-clock ceiling per song | identical |
| 13 | USD ceiling per song (booked, uncached-equivalent) | one value for all arms |
| 14 | Critique rounds | identical (0; `--critique 0` set explicitly, the default is 1, rv:2031) |
| 15 | Native fill | none in either arm |
| 16 | Final pipeline: compile, ingest, merge, export, oracle | identical code path and commit |
| 17 | Provider-side rerun rule, key switching, no resend of uncertain requests | identical |
| 18 | Order and cache exposure | balanced rotation; cost reported with and without cache credit |
| 19 | Workers and concurrency | identical (1) |

Under these rules b47's P+ is close to the strong baseline already; plain P (one call, codes only) is the weak
baseline and is not needed for the owner's question.

## 3. (c) Complete new songs only

- The route as shipped composes the MG-060 reference with a hard-coded system text (b9 R-facts; b29 C4), and its tools
  call the reference "the song you are writing against" (rv:2022-2024). Every window is written into a base snapshot
  (fsw:381-412). That is window editing of a song frame, not a fresh song.
- Requirements for the study route (MG-1133 brief input plus a new acceptance item): start from an empty song built
  only from the brief's structured fields; every note in the exported MIDI must come from an accepted model answer in
  this run (provenance check against the wire log); no reference notes in any snapshot (a planted test with the MG-060
  reference loaded must fail); no native fill; one complete export per song.
- "Complete" means all required parts in all sections of the declared form (section 5, Q5-Q7), not "every window task
  accepted". Window acceptance is a process event; completeness is a property of the MIDI file.
- Plainly: where the owner's question governs, b47's window design is replaced, not extended. Window tasks remain the
  route's internal mechanics, and Y stays only as a mechanism secondary.

## 4. (d) MCP terminology

Three different things that the design documents and steer text sometimes call "MCP":

1. **In-process registry and harness client tools.** The fullsong T arm offers client tools through the provider's tool
   loop (`ai::runToolLoop`, fsw:401). They are `evaluate_metrics`, `evaluate_diagnose` and `evaluate_compare`
   (`src/orchestration/durable_critique.cpp:428, 450, 484`, offered at fsw:396), plus, only with `--rich-tools yes`,
   harness readers `score_*`, `window_check_draft` and `metrics_catalog` (rv:1694-1850). The code says the registry's
   `score.*`/`evaluate.*` tools "cannot read a workflow draft branch, so the score readers below are harness tools with
   the same meaning" (rv:1663-1668). Only `metrics_catalog` calls `mcp::ToolRegistry` in process (rv:1834-1842, via
   `mcp::inAppRegistry()`, rv:2028). Nothing crosses an MCP transport.
2. **The stdio MCP server.** The `midigenesis` server exposes registry tools over JSON-RPC stdio, addressed by opaque
   workspace session and project ids. Different binding (workspace), different handler entry, different limits.
3. **Claude Code over MCP.** An external agent client with its own loop, context management, retries and budget
   accounting, calling the stdio server. This is a different system under test, not a transport detail.

Rule for the study: name the arm "typed musical tool access" (or "read-only song tools" if the set stays harness-only).
No sentence may say MCP tools, MCP transport or "over MCP" unless **MG-1135** (proposed, not allocated; steer 13.R4 H2:
"in-app adapter vs stdio MCP parity, pinned allowlist/schema/handler digests, transport label") is recorded pass on the
study build. Even then parity licenses only "the same handlers and schemas as the stdio MCP server"; it does not
license any claim about Claude Code over MCP. The agreed-direction line in steer 13.R4 item 3 ("do the MCP tools improve
full MIDI songs?") must be reworded in the amendment.

## 5. (e) The binary qualification endpoint

A song is **qualified** (1) only if every component holds; otherwise 0. Definitive technical failure, refusal in
content, invalid export or a ceiling stop is 0. Unstarted administrative rows are missing, not 0 (13.R3 section 4).
All components are computed by an oracle that is not the product's validator, from the exported `.mid` and the wire
log, at a commit pinned before the pilot.

| Id | Component | How it is checked independently |
|---|---|---|
| Q1 | Run completed: normal end record, no unresolved `uncertain` request, no ceiling stop | Oracle reads the wire log and end record; frozen provider-side/model-side classifier (b47 5.7) tested on planted logs |
| Q2 | One export exists and matches its recorded sha256 | Oracle recomputes sha256 from the kept file; index cross-check |
| Q3 | Independent SMF parse | Parsed by the MG-1037/1038 SMF oracle (not the product reader); format, track count, PPQ, end-of-track, no malformed events; planted corrupt files must fail |
| Q4 | Tempo and meter map | One tempo event equal to the brief tempo (to the microsecond-per-quarter rounding); time signature 4/4 at tick 0 and no other |
| Q5 | Length | Exactly the form's bars: last note-off at or before the end of bar 32, at least one onset in the last section; nothing after the end |
| Q6 | Required parts present | Each of the brief's 4 roles is a non-empty track; drums on the percussion channel |
| Q7 | Section coverage | Every required role has at least one onset in every section the form marks it required in (rule table fixed before the pilot) |
| Q8 | Declared hard ranges | Pitches inside the role's declared range table, velocity 1-127, duration > 0, no same-pitch overlap on a track (stuck notes) |
| Q9 | No reference or protected material | Exact note-sequence and pitch-interval n-gram overlap with the MG-060 reference and dev fixtures below a fixed threshold; planted copied tracks must fail |
| Q10 | Provenance | Every exported note traceable to an accepted model answer in this run's wire log; no native-filled note; no offline fallback part (MG-1141 flag, rulings 70 item 4) |

Kept out of the primary on purpose: in-key share, density, harmony, novelty and every metric guard (13.R3: no soft score
as quality). They stay descriptive. Checks for the endpoint as a whole: positive and negative planted fixtures per
component; a second implementation or hand-computed goldens for Q4-Q8; agreement with the product validator reported
as a table (disagreements listed, never resolved by the product); thresholds frozen by someone who has not seen the
tool list. Circularity is weaker here than in b19's Y because the strong baseline gets the same validator feedback,
and the endpoint is a file property, not the grader's verdict.

## 6. (f) The 23-tool subset, the real registry and the caps

### 6.1 The 23 names are all registered (in-app registry at 3190b5597)

| Tool | Registration | In any role set (`src/orchestration/role_tools.cpp:31-94`)? |
|---|---|---|
| mgl.validate | `src/mcp/mgl_tools.cpp:320` | yes (lead_composer, form_specialist) |
| score.summary / sections / notes / harmony / motifs | `src/mcp/inspection_tools.cpp:475, 492, 501, 514, 527` | **no** (roles use core `song.*` readers instead) |
| engines.search | `src/mcp/inspection_tools.cpp:539` | yes (genre_specialist) |
| generator.describe | `src/mcp/generator_tools.cpp:278` | yes (genre_specialist) |
| generator.run | `src/mcp/generator_tools.cpp:288` | **no** |
| harmony.progression / cadence / voicing | `src/mcp/harmony_tools.cpp:360, 372, 428` | yes |
| melody.motif / phrase / constrained | `src/mcp/melody_tools.cpp:361, 370, 379` | yes (melody_specialist) |
| rhythm.drums / groove / accent | `src/mcp/rhythm_tools.cpp:511, 519, 528` | yes |
| arrangement.templates / sections | `src/mcp/arrangement_tools.cpp:445, 453` | yes |
| arrangement.density | `src/mcp/arrangement_tools.cpp:423` | **no** |
| evaluate.gate / diagnose | `src/mcp/evaluation_tools.cpp:634, 707` | **no** |

The interop catalog fixture lists 80 registry tools (`tests/fixtures/mcp/interop/tools.catalog.txt`).

### 6.2 Caps

- Per role: at most **16** tools (`include/midigenesis/orchestration/role_tools.h:26`, `kMaxRoleTools`; enforced at
  `src/orchestration/role_tools.cpp:199`).
- Per request: at most **20** strict tools (`include/midigenesis/ai/toolloop.h:20`, `kMaxStrictTools`; refused at
  `src/ai/toolloop.cpp:58`), at most 24 optional parameters and 16 union-typed parameters across strict schemas
  (`include/midigenesis/ai/structured.h:42-43`; `src/ai/toolloop.cpp:59-60`).
- Default tool loop: 8 provider calls (`toolloop.h:52`), results clipped at 16000 characters (`toolloop.h:55`).

So the 23-tool candidate breaks both caps: it cannot be one role's set (16) and cannot be offered in one request (20).
Nine of the 23 are in no role set, and the five registry `score.*` readers need an opened workspace session and cannot
read a draft branch (rv:1664-1666). It also changes the treatment from "reading and checking" to "generation
assistance" (generator, melody, rhythm and harmony generators), which is a legitimate owner choice but a different arm.

### 6.3 A factual break in b19/b47

b19 2.2/2.7 and b47 2.3/2.4 freeze `--rich-tools no` and say arm T gets the six read-only tools. At 3190b5597 (and on
`origin/chore/reserve-share-midi-quality` @ 3df1337d6, the branch head at writing, line 2088 onwards) the harness readers and `window_check_draft` are added
**only** when `--rich-tools yes` (rv:2029, 2041-2044). With `--rich-tools no`, T gets only the three `evaluate_*`
critique tools (fsw:396), which return metric values of any family (`durable_critique.cpp:428-447`) and so reopen the
guard-overlap problem (b15 F1(a)). Either MG-1133 (FS-B: fixed tool subset, turn bound, brief inputs) plus the unallocated FS-D
strict removal of `metrics_catalog` and `evaluate_*` builds a new fixed-subset flag, or the protocol must say
`--rich-tools yes` and then also remove `metrics_catalog` and the `evaluate_*` tools by a strict flag. b47's
"[engineering confirms]" list must add this.

### 6.4 What the lead must provide before the tool set is frozen

1. The role binding: which role profile(s) each window and stage runs as, and whether the binding is session,
   workspace or harness.
2. The exact per-role, per-stage tool list (intersection of the role set and the study subset), at most 16 per role and
   20 strict per request, with the optional- and union-parameter counts.
3. For each tool: source (registry, core song tool, harness), handler entry, input/output schema sha256, handler
   digest, side-effect class, and the snapshot it reads (draft branch or base).
4. The loop settings: `--tool-turns`, maxIterations, the MG-1101 final turn flag, parallel tool calls on or off,
   result clipping, tool-definition token cost per request.
5. MG-1135 status and the transport label the paper may use.
6. A census on a 0 USD mock run printing the tool list actually offered per request in each arm (hash-matched to the
   protocol).

## 7. (g) Budget counting

Every item below counts toward the song's equal ceiling and toward study spend, in booked uncached-equivalent USD,
with billed USD reported beside it:

- every provider request: first drafts, tool-use turns, the **MG-1101 final no-tool turn** (inside the request ceiling,
  not on top of it), repairs and critique;
- tool-definition tokens and tool-result tokens as input on every request that carries them;
- thinking/effort tokens as output;
- **failed attempts**: invalid answers, loop-limit stops, refusals in content, a window that exhausts its repairs, and a
  final turn that is invalid; they are the cost of trying, not waste to drop;
- provider-side failures: tokens booked for any request that reached the model; an `uncertain` request booked at its
  reservation until reconciled; zero-token spend refusals booked at 0 but counted operationally;
- reruns: attempt-1 spend counts in study spend; the equal ceiling applies per attempt; the outcome is the last attempt
  that reached the model (b47 5.7);
- wall time includes tool execution.

Cost planning must use the **all-attempt** cost distribution, including failed, capped and halted songs. The
s2-midi-lane facts quoted in 13.R3 show why: the mean charge among committed songs (0.696 USD) is about 1/67 of the
worst-case estimate (46.70 USD); a commit-only mean understates the cost of an attempted song.

## 8. (h) Funding: 40/300/60 versus b19 and b47

| | 13.R3 | b19 | b47 rev 2 |
|---|---|---|---|
| Pilot | 40 (16 attempts, 8 briefs x 2 arms) | cap 50 (24 songs) | cap 55 (24 songs) |
| Evaluation | 300 | about 310-337 incl. 10% reruns | 305-336 incl. 10% reruns |
| Contingency / reserve | 60, protected | 40 | 40 |
| n | multiples of 10, min 60, max 150, from all-attempt pilot charges | max 60, from pilot SD | max 60, from pilot SD with 80% upper limit |
| Arms | 2 | 3 | 3 (fallback 2) |

Critique:
- b19/b47 spend 12-14% of the money on a 24-song pilot whose outcomes never enter the analysis, then cap n at 60. For
  the owner's binary endpoint n = 60 is underpowered for any plausible effect (section 9).
- The three-arm design costs 3 songs per brief for a mechanism split (P vs P+) that the owner did not ask for. Under
  the owner's question the right comparison is T against the strong baseline only. The P-vs-P+ split can be a 0 USD
  local Qwen side table.
- 13.R3's split is the better frame: 40 pilot / 300 evaluation / 60 contingency, with the contingency holding ceiling
  overruns, reruns and `uncertain` reservations, and unused money unused. Two arms at b47's mid price (P+ 1.325, T
  2.466; pair 3.79 USD per brief, no rerun share) give about 300 / 3.79 = 79 pairs, rounded down to 70; at the low
  price (0.6 x) about 131 -> 130; at the high price (2 x) about 39 -> no-go under the 60 floor. Engineering's T2
  aisong figure (0.6-1.0 USD per tools-on song, steer 13.R4 Q4) is a different route and a hint only.
- b47 prices are from the reference-edit window route. The new route (empty start, base facts inline, Q10 provenance,
  one ceiling) is unpriced until the 0 USD mock census and the pilot.
- n is set from the all-attempt cost of the pilot (conservative per-arm allowance, for example the 80% upper limit of
  the mean, or 13.R3's 1.5 x largest eligible charge as a check), never from pilot outcome differences. Discordance
  from 8 pilot pairs is too noisy to size n (a 95% interval on a share from 8 pairs spans roughly 0.05-0.65).

## 9. (i) n, power and precision for the paired binary endpoint

Simulation with `python -I` (standard library only), 10,000 replicates per cell, seed 20261210. The script was not
committed with this part (no path, commit or sha256), so the table is **unverified until lane L4 (b88) recomputes it**
with an independent script whose path, commit and sha256 are stated. b74 spot-checked the normal-approximation n
values below (233, 102 and 56 pairs at D = 0.30). Model: per pair,
T-only success b = (D + diff)/2, P-only c = (D - diff)/2, both-success = both-fail = (1 - D)/2. "Power m10" = share of
replicates whose Newcombe method 10 95% lower limit is above 0. "Power McN" = exact conditional McNemar two-sided at
0.05 with b > c. "Half-width" = median of (U - L)/2 of the method 10 interval. The implementation reproduces the
published golden row (20, 12, 2, 16): method 10 0.056156 to 0.329207; method 8 0.061805 to 0.324162.

Cells are "power m10 / power McN / half-width".

| Discordance D | Difference | n = 60 | n = 90 | n = 120 | n = 150 |
|---|---|---|---|---|---|
| 0.10 | 0.05 | 0.17 / 0.10 / 0.082 | 0.29 / 0.20 / 0.067 | 0.40 / 0.30 / 0.057 | 0.49 / 0.41 / 0.051 |
| 0.10 | 0.10 | 0.73 / 0.57 / 0.080 | 0.96 / 0.90 / 0.064 | 0.99 / 0.98 / 0.055 | 1.00 / 1.00 / 0.049 |
| 0.20 | 0.05 | 0.12 / 0.08 / 0.113 | 0.18 / 0.13 / 0.092 | 0.21 / 0.16 / 0.080 | 0.27 / 0.21 / 0.071 |
| 0.20 | 0.10 | 0.39 / 0.31 / 0.110 | 0.59 / 0.50 / 0.090 | 0.70 / 0.63 / 0.078 | 0.80 / 0.74 / 0.070 |
| 0.20 | 0.15 | 0.79 / 0.71 / 0.107 | 0.93 / 0.90 / 0.088 | 0.98 / 0.97 / 0.076 | 0.99 / 0.99 / 0.067 |
| 0.20 | 0.20 | 1.00 / 0.99 / 0.103 | 1.00 / 1.00 / 0.084 | 1.00 / 1.00 / 0.072 | 1.00 / 1.00 / 0.065 |
| 0.30 | 0.05 | 0.11 / 0.07 / 0.137 | 0.14 / 0.10 / 0.112 | 0.16 / 0.13 / 0.097 | 0.20 / 0.16 / 0.087 |
| 0.30 | 0.10 | 0.30 / 0.22 / 0.134 | 0.42 / 0.33 / 0.111 | 0.52 / 0.46 / 0.096 | 0.63 / 0.57 / 0.086 |
| 0.30 | 0.15 | 0.59 / 0.49 / 0.132 | 0.78 / 0.70 / 0.108 | 0.88 / 0.84 / 0.094 | 0.93 / 0.92 / 0.084 |
| 0.30 | 0.20 | 0.86 / 0.80 / 0.128 | 0.96 / 0.94 / 0.105 | 0.99 / 0.98 / 0.091 | 1.00 / 1.00 / 0.081 |
| 0.40 | 0.05 | 0.09 / 0.06 / 0.157 | 0.11 / 0.08 / 0.129 | 0.14 / 0.11 / 0.111 | 0.16 / 0.13 / 0.100 |
| 0.40 | 0.10 | 0.23 / 0.17 / 0.155 | 0.33 / 0.27 / 0.128 | 0.41 / 0.36 / 0.111 | 0.50 / 0.45 / 0.099 |
| 0.40 | 0.15 | 0.47 / 0.37 / 0.153 | 0.63 / 0.56 / 0.126 | 0.76 / 0.71 / 0.109 | 0.85 / 0.82 / 0.098 |
| 0.40 | 0.20 | 0.72 / 0.63 / 0.150 | 0.88 / 0.84 / 0.122 | 0.95 / 0.93 / 0.106 | 0.98 / 0.98 / 0.095 |

(D = 0.10 with difference 0.10 means every discordant pair favours T; it is a bound, not a plausible case.) The normal
approximation for 80% power, n = ((1.96 sqrt(D) + 0.8416 sqrt(D - diff^2)) / diff)^2, gives for D = 0.30: 233 pairs at
0.10, 102 at 0.15, 56 at 0.20, in line with 13.R3's figures (236, 105, 59).

Reading:
- At 60-150 pairs only large effects are reliably detected: a difference of 0.15 needs D near 0.20 or lower at n 90+;
  a difference of 0.10 needs D near 0.10, or n well above 150 at D 0.30.
- Half-widths are 0.05-0.16. At a plausible D of 0.2-0.3 and n 70-130, expect 0.08-0.13. So the study is a precision
  estimate, not a test. That suits the exploratory label; it must be stated in advance with this table recomputed at
  the funded n, as b47 3.5 does for its own design.
- n comes from cost (section 8), and this table is quoted, not used to pick n after seeing pilot discordance.
- Independent oracle: the primary interval is computed by the analysis oracle at a pinned commit, with method 10 per
  rulings 36 (numerator max(eh - fg - n/2, 0) when eh > fg), the published golden rows of b47 5.3 passing first. The
  repo function labelled method 10 computes method 8 and must not be used until MG-1129 lands. A standard-library
  cross-check like the one above is a parity check, not the oracle of record. Missingness: worst and best bounds over
  the intended panel beside the primary (13.R3 section 4); all four paired counts reported.

## 10. (j) Contents of the prospective amendment

The amendment supersedes nothing silently: it quotes and leaves intact every sealed file it replaces.

1. Supersession: `study400-funding-triggers.md` and amendments 001-004 quoted with commit and sha256 and kept unedited
   as the documented alternative; the 003 draft and the unsealed 005 draft named and withdrawn; b19/b47 named as
   superseded design drafts.
2. The owner's question verbatim, with the owner's words and EST time of approval; the estimand (assigned access, not
   per-call value, not transport, not beauty).
3. Arms: strong plan-only baseline and T; the resource-matching table of section 2; the shared and T-only strings.
4. Route qualification: fresh complete song from an empty state (section 3); MG-1101, MG-1127, MG-1128, MG-1133,
   MG-1134 recorded pass on the named study build; MG-1129 before analysis; the `--rich-tools` correction (6.3).
5. Tool set: exact list, sources, schema and handler digests, role bindings, the 16/20/24/16 cap checks, the offered-
   tool census; MG-1135 status and the permitted wording.
6. Endpoint: components Q1-Q10, tolerances, edge cases, oracle commit, planted fixtures, validator agreement table.
7. Equal maximum resources: every ceiling (USD, input and output tokens, requests, tool rounds, wall time) and the
   counting rules of section 7.
8. Briefs: generated grid, custody, salt, seal, overlap audits finished before the evaluation set opens; separate pilot
   stream; strata.
9. Pilot: size, 40 USD cap, all-attempt cost is its only use, outcome-blind outputs.
10. Funding: 40/300/60, the per-arm allowance rule, n rule (multiples of 10, min 60, max 150), no-go rule, the dated cap
    and new keys.
11. Analysis: Newcombe method 10 at 95% with goldens, method 8 beside it, four counts, missingness bounds,
    sensitivities (attempt-1 ITT, pairs without ceiling stops), precision table at the funded n, exploratory wording
    with no verdict words in the abstract.
12. Secondaries: qualified songs per USD; mechanism measures (Y, A1/16, tool calls by tool, checks used) descriptive.
13. Provider-side rules: classifier, rerun once as the same cell, key switching, no resend of `uncertain` requests.
14. Registration: public hash of the frozen protocol before the first paid send; an independent methods reviewer named
    and reading before freeze.
15. Deviations, song keeping (`.mid` with sha256 index), operator fields, and the optional owner listening appendix as
    a separate descriptive table.
16. Scope in the title: one model, one route, one template, one effort, one tool set.

## 11. b47 rev 2 sections the owner's question replaces

1.1 title and 1.3 question (window validity -> complete qualified songs); 1.4 E1-E3 and delta = 1/16 (S2 becomes the
primary, Y a mechanism secondary); 2.2 three arms (two arms; P+ is the strong baseline); 2.3 per-arm caps C_a (one
equal ceiling); 2.3 `--context none` (base facts for all arms) and `--rich-tools no` (see 6.3); 3.5 t-based sizing and
the n cap of 60 (paired-binary precision, n 60-150); 3.6 budget split (40/300/60, two arms); 4.2 primary definition;
4.3 S2 conditions (replaced by Q1-Q10; guards leave the endpoint); 5.1-5.5 analysis and result categories; 6.2 pilot
size and cap; 6.3 T3''/T4'' noise triggers (cost-only funding). Sections that carry over almost unchanged: 2.7
blinding and operator fields, 3.2-3.4 grid, custody and seeds, 5.6-5.7 exclusions and provider-side rules, 7-9
outcome-blind rules, deviations and song keeping.

## 12. Verdict

b47 revision 2 is a well-built answer to the b15 and b54 red teams, but it answers a narrower question than the owner
asked: first-attempt grader compliance on window tasks inside a route that still edits a reference frame, compared
across three arms with arm-specific caps. The owner's question (the probability of delivering complete, independently
qualified MIDI songs under equal maximum resources against a strong plan-only workflow) is the better scientific and
practical target, and the design should be rebuilt around it: two arms, the strong baseline matched on the nineteen
resources of section 2, one equal ceiling with stops scored as failures, a ten-component binary endpoint computed by
an oracle independent of the product validator, budget counted over every attempt and every turn, and 40/300/60
funding with n of 60-150 set from all-attempt cost. The price is precision: at realistic discordance (0.2-0.3) and the
n the money buys (about 70-130 pairs at mid to low prices), only differences near 0.15-0.20 are likely to be resolved,
and half-widths near 0.08-0.13 must be stated in advance as the expected result, not discovered afterwards. Two
blocking facts come before any of this: the tool set as frozen in b19/b47 does not exist under `--rich-tools no`
(rv:2029, 2041-2044; fsw:396), and the 23-tool candidate breaks the 16-per-role and 20-per-request caps. No sentence
may say "MCP" until MG-1135 is recorded pass, and even then not "Claude Code over MCP". Nothing here is a reason to
start spending; the prospective amendment of section 10, with the owner's own words, comes first.

<!-- part-5-7-8-9-11.md -->
# B70 parts 5, 7, 8, 9 and 11: research's sections for the 13.R4/13.R5 exchange

Doc-only research agent, 2026-12-10 (EST), branch `research/paper`. A draft for the research lead. Nothing was built,
run, sent, sealed, spent or committed. No existing file was edited. No sealed-set path was opened, listed or searched.
No RP id is allocated here. **Outcome-blind:** this file gives no RC1 outcome, adherence value, interval, rank or
count taken from results. It records no owner listening finding, because none is recorded yet (section 7.4).

Sources read:
- 13.R3 and 13.R4 in `docs/lab/engineering/steer.md` on `origin/round8/integ` (c75cc899b): 13.R3 §§1-10 and 13.R4
  with the engineering dispositions and "For ChatGPT's 13.R5".
- agents-1210b: b1, b5 (Revision 2), b10, b13, b16, b19, b22, b24, b25, b29, b36, b40, b42, b43, b44, b46, b47, b49,
  b51, b54, b64, read as at research/paper bf62f47d6 (pins of the main inputs: b5 @ bd650a915, b16 @ 6ec6e43db, b22 @
  7be479b29, b40 @ 812556feb, b42 @ 0bde4ae8d, b46 @ d4f159ca3, b47 @ eb3e521dd, b49 @ 3aee0fd16, b54 @ 9dd0556c9).
  The b84 revision also reads part 4 of b70 @ 9af7b329b and b81 @ 375d33afd.
- `rulings-2026-12-10.md` §26, §34, §36, §38, §44, §50 @ bf62f47d6; §67 and its correction, §70 @ 531a64398 (b84 revision).
- `docs/lab/paper/ledger.json` @ 010fd163d: 181 features. RP-031 is the only `in_progress` one, and RP-187 is the last id.
- `ledger-audit-2026-12-09.md` @ 010fd163d rows RP-188..RP-195. These are proposed in the audit and are **not** in ledger.json.

Short names: T1..T11 are the 11 topic files of the a9/b1 map. T1 `paper/README.md`, T2 `paper/manuscript.md`, T3
`paper/technical-report.md`, T4 `paper/assertionoutline.md`, T5 `paper/experiments.md`, T6 `paper/deviations.md`, T7
`paper/sources.md`, T8 `paper/reviews.md`, T9 `paper/candidate-studies.md`, T10 `paper/findings-backlog.md`, T11
`docs/lab/songwriter-guide.md`. "Record 8" is the registered 400 USD protocol once it is registered (b1 §3, rulings
§26 item 1).

---

## 5. R19-01..R19-40 dispositions

### 5.1 Categories

Each R19 task is in exactly one category.

| Category | Meaning used here |
|---|---|
| existing RP | The task's whole acceptance already sits inside a named RP's acceptance. |
| extend RP | The task adds scope to a named RP. Here these are always RPs proposed in `ledger-audit-2026-12-09.md` (RP-188..195) and not yet in ledger.json, so the lead allocates them (b16 §5 step 2) and adds the scope. No id is created here. |
| new RP (proposed, no id) | Live work that no RP covers. The lead allocates an id with `plan_id: R19-NN`. |
| done | The output exists in a research file. All that is left is the merge into its target (section 9). |
| superseded | A later design makes the task moot. |
| duplicate | Another R19 task covers it. The other task is named. |
| blocked on evidence | Waits on T6 or on released RC1 evidence. T6 is not earlier than Sun 12-13 about 08:00 EST (b13 §4). |
| blocked on engineering | Waits on product or tooling work, or on a leg that only engineering can run. |
| blocked on owner | Waits on an owner decision or an owner action. |

### 5.2 Table

| R19 | Title (short) | Disposition | One-line reason |
|---|---|---|---|
| 01 | RC1 closeout inventory | blocked on evidence | Trackers b13, b49 and paperwork b21, b53 are ready. The final rows need the T6 verdict and released records. |
| 02 | A-J result slots | blocked on evidence | The outcome-free skeleton b51 and the patch queue b44 are ready. Slots fill only from released evidence. |
| 03 | Failure and methods lessons | duplicate (of R19-18) | b40 §6 covers the plan, loop, billing, repair and measurement classes within the one crosswalk. |
| 04 | Lane separation | done | Lane rules were fixed before any outcome (rulings §34, §35, §41). The numeric fill goes through R19-02. |
| 05 | Old study crosswalk (H2/H3, T1-T6) | superseded | The part 4 design replaces H2/H3 (and b19/b47, which had replaced them). The old files are quoted, never edited (b42 items 10, 14). |
| 06 | Tool and route fidelity inventory | extend RP (revised 12-10) | Part 4 §6 reopens it: the 23-name set breaks the 16/20 caps, and b19/b47's six-tool set does not exist under `--rich-tools no`. The route-native list waits for the lead's §6.4 items. Parity is MG-1135 (proposed). |
| 07 | Primary rubric and oracle (NE5') | extend RP (RP-190, audit-proposed) | Part 4 §5 defines Q1-Q10; the planted pass and fail cases are owed, under the 400 USD design feature. |
| 08 | Owner O4 receipt | done | b5 Revision 2, b36, b43 and the b64 draw script, with rulings §34 O-h, §44 and §50. |
| 09 | A-D reuse matrix | blocked on evidence | b40 §2-§5 holds provisional classes. Final classes wait on T6 (b40 §7 item 4). |
| 10 | Claim-matrix patch | new RP (proposed, no id) | RP-184 is done, so new work needs a new id (audit precedent: RP-034 to RP-188). Non-outcome parts can start now from b17 P1-P7 and b3. |
| 11 | Reproduction receipts W, WSL, macOS | blocked on engineering | No Track B leg or EBR-007 record exists yet (H6). Research only reads the receipts. |
| 12 | Tool-use literature | done | b3, b17 §1.3 and lit-sweep-2026-12.md. Only a ToolLLM gap check stays, appended to b3. |
| 13 | Symbolic music literature | duplicate (of R19-12) | ComposerX and CSyMR are already registered (b3, b17). |
| 14 | Documentation census | done | b1 (570 files in scope) and agents-1210/a9; the counts are fixed by rulings §26. |
| 15 | Matched-arm contract | extend RP (RP-190, revised 12-10) | Part 4 §2 replaces per-arm caps C_a with 19 matched rows and one ceiling; the contract is not done. FS-D and MG-1133 are the engineering hand-off. |
| 16 | Fresh brief sampling | blocked on owner | b47 merges b14's custody steps with b19's grid briefs. Custodian, salt holder and pool size are owner decision 3 in b42 (D-8). |
| 17 | Limitations and negative results | extend RP (RP-192, audit-proposed) | b46 is the outcome-blind draft. It adds §36, §38 and the route-B limits to the per-entry disclosure register. |
| 18 | Lesson, requirement and next-study crosswalk | done | b40 §6 lists 53 lessons with requirement types. The 9 flagged lessons go to R19-32. |
| 19 | Paired analysis and power | extend RP (RP-190, revised 12-10) | Part 4 §11 replaces b47 3.5, and part 4 §9 is a new power table, unverified until L4 (b88) recomputes it. |
| 20 | Independent oracle cases | duplicate (of R19-07) | The same NE5' cases. |
| 21 | Funding amendment text | blocked on owner | Part 4 §11 replaces b47 6.2-6.3; the amendment text follows part 4 §8 and §10. It needs the owner's new dated cap and keys (b42 item 11), and the part 4 funding rule (40/300/60) drafted. |
| 22 | Novelty synthesis | duplicate (of R19-12) | The "no first-ever claim" wording stays in b3. |
| 23 | Ledger and Spec Kit profile | done | b16 gives options A, B and C and recommends C. The decision is the owner's (b42 item 19). |
| 24 | Owner listening report | blocked on owner | The O4 session is the owner's, after O ends and once the MG-1140 packet tool exists. Template: b5 §10. |
| 25 | Internal manuscript patch | blocked on evidence | The b44 queue is ordered. Its slots and numbers wait on T6. |
| 26 | Technical report patch | blocked on evidence | Needs R19-01, R19-09 and R19-11. |
| 27 | Songwriter guide patch | blocked on evidence | The b10 draft rows exist. The open rows wait on O and the O4 counts (b10 line 88). |
| 28 | Preregistration draft | extend RP (RP-190, audit-proposed) | The b47 draft exists. RP-190's acceptance ("protocol frozen in its own file, every red-team finding dispositioned") moves to the part 4 design (two arms, Q1-Q10), drafted in b75 v3. |
| 29 | Independent design red team | extend RP (RP-190, revised 12-10) | b54 covered b47 (2 blockers, 10 majors). An independent red team of part 4 and v3 is owed (L8; b82 on v3 pending). Dispositions go into R19-28. |
| 30 | Venue and artifact plan | blocked on owner | The owner's publication decision (b42 item 12, D-9) comes first. Until then it stays in the backlog. |
| 31 | Map of docs outside paper/ | done | b1 §4. |
| 32 | Readiness register | extend RP (RP-190, audit-proposed) | Sources: b22's critical path, b40's 9 flagged lessons and b19 2.10. RP-190's acceptance already asks for "readiness tracker with no open prerequisite". |
| 33 | Independent closeout review | blocked on evidence | Samples claims from R19-25, R19-26 and R19-09, all of which wait on T6. |
| 34 | Next-study scientific review | duplicate (of R19-29) | The second pass is the b54 disposition step. |
| 35 | Protocol and brief freeze checklist | duplicate (of R19-32) | One readiness and freeze list. |
| 36 | REV01-18 closeout | extend RP (RP-189, audit-proposed) | rev18-reconciliation.md and rev-status are the base. RP-189 already closes the review records. |
| 37 | Topic merge packet | existing RP (RP-194, audit-proposed) | RP-194 is the X06 documentation cut, decided and not yet run. MG-1099 runs it. |
| 38 | Final lessons hand-off | duplicate (of R19-18) | Ranked inside b40 §6. |
| 39 | Owner decision packet | done | b42 holds 23 decisions in order of what blocks first. The closeout counts come from R19-01, not from a second packet. |
| 40 | Transition acceptance | duplicate (of R19-39) | The lead's signed checklist is the last part of the same packet. |

Note on RP-194: it is named in the audit but not yet in ledger.json. Its acceptance already covers R19-37 completely,
which is why R19-37 is "existing" and not "extend". If the lead counts only ids present in ledger.json, R19-37 moves to
"extend RP". RP-031 (the only `in_progress` ledger feature) covers no R19 task fully. Its report skeleton feeds R19-02.

### 5.3 Counts

| Category | n | R19 ids |
|---|---:|---|
| existing RP | 1 | 37 (RP-194) |
| extend RP | 9 | 06 (revised 12-10, part 4 §6); 07, 15, 19, 28, 29, 32 (RP-190; 15, 19, 29 revised 12-10 to part 4); 17 (RP-192); 36 (RP-189) |
| new RP (proposed, no id) | 1 | 10 |
| done | 8 | 04, 08, 12, 14, 18, 23, 31, 39 |
| superseded | 1 | 05 |
| duplicate | 8 | 03, 13, 20, 22, 34, 35, 38, 40 |
| blocked on evidence | 7 | 01, 02, 09, 25, 26, 27, 33 |
| blocked on engineering | 1 | 11 |
| blocked on owner | 4 | 16, 21, 24, 30 |
| **Total** | **40** | |

Compared with b29 §3 (accept 7, accept-amended 14, already done 9, merged 9, rejected 1), work that landed after b29
moved tasks to done, duplicate or an RP extension: b40 (03, 18, 38), b42 (39, 40), b46 (17, now an RP extension), b47
(28) and b54 (34; 29 reopened as an RP extension by part 4). R19-30 changes from "reject" to "blocked on owner", because this taxonomy has no reject: it waits on D-9.
Live work at 0 USD after this table: 06, 07, 10, 15, 17, 19, 28, 29, 32, 36 (06 waits in part on the lead's part 4
§6.4 items). Parked work: 7 waiting on evidence, 1 on engineering and
4 on the owner.

---

## 7. Listening appendix for the 400 USD study

### 7.1 Status and limits

- **Owner-only.** One listener, the owner. There is no participant study and no volunteers. b42 decision 8,
  recommended option A, keeps the optional owner session and removes the old volunteer plan O07 by a forward
  amendment.
- **Descriptive only.** Counts only: no test, no p, no interval, no pooling with metrics.
- **Outside the primary.** It is never a primary or secondary outcome, never in the abstract, and never evidence of
  quality (b47 §5.8, b19 2.8, b15 F24-F25). Under the no-participant rule no listener outcome is evidence of quality.
- **Optional.** If the owner chooses b42 option B, b47 §5.8 is removed and nothing else in the study changes.

### 7.2 Design (reuses the LP1 packet of b5 Revision 2; proposed, not registered)

| Item | Rule | Source |
|---|---|---|
| Pairs | At most 20 complete pairs from the primary contrast (T vs P+), one per brief, by seeded draw. Part A is labelled "conditional on both songs passing", with strata counts. | b47 §5.8; b19 2.8; 13.R3 §3C |
| Seeds | One draw seed and one order seed, fixed in the study's listening protocol before any study song exists. They are new seeds; the RC1 seeds 20261210 and 20261211 are not reused. The order seed sets sides, presentation order and blind codes. | rulings §34 O-h, §44 |
| Garbage screen (part B) | At most 10 excerpts rated usable, weak or garbage, drawn from all study arms with the part-A songs left out. Cut first if time runs short. | b5 §2, §3; rulings §34 |
| Excerpt | 45 s from the first bar line at or after 30% of length. Short songs are padded with silence and the start is never moved earlier. 15 ms fade-in, 1 s fade-out. The section where the excerpt starts is recorded for both sides. | b5 §4; b36 §2, §4 |
| Level | RMS matched to -23 dBFS with a -1 dBFS peak ceiling. BS.1770-5 integrated loudness is logged as a check only, never used for matching. Pairs that differ by about 1 LU or more are flagged. | b5 §5; b43; rulings §50 |
| Renderer | FluidSynth with FluidR3_GM for the whole packet. The oscillator fallback needs a dated ruling and applies to a whole packet. | b5 §5-§6; rulings §34 |
| Session | One session of at most 60 minutes. Time stamps per item, part-A halves reported, one short pause, "no preference" stated as a valid answer. | b5 §14; b36 §5-§6, §9; b25 §(3) |
| Key | The answer key is kept outside the listening folder. The limitation text and the report table are committed before the session. The sheet's sha256 is committed before any unblinding. The unblind step refuses a changed sheet or a changed limitation text. | b5 §2, §10; b36 §7 |
| Report | Part A: T preferred, P+ preferred, no preference, not rated, plus side A chosen (a position description), overall and per half. Part B: usable, weak, garbage, not rated, per arm. Eligible, selected, listened and missing counts, plus session length. | b5 §10; 13.R3 §3C |
| Missing | Reported as missing, with no replacement draw after ratings start. If fewer pairs are eligible, all of them are used and none is picked by hand. | rulings §34; 13.R3 §3C |
| Wording | b25 §(2) limitation text, adapted from F vs O to T vs P+. | b25 §(2) |

**Masking limits, stated in the paper.** Length and instrumentation can reveal the arm or be real musical
differences. The study's four-track template and the equal 45 s excerpts reduce these cues but cannot remove them. The
owner built the system and knows which arms exist, so the listener is neither naive nor independent (b25 §(1), last
two rows). No source read by b25 tests where an excerpt should start, or whether 45 s represents a song (b25 "Gaps").

### 7.3 Engineering dependencies

- The packet tool is MG-1140 (allocated; formerly PB-35, b22), built on MG-1045 and the MG-294/MG-284 render path
  (rulings §66, §67 as corrected at 531a64398; MG-1102 is the lock and edit-cost oracle, not rendering): `studio listen packet` / `unblind`, `mg_evidence listening-check`, and the
  `blind_listening` fade-in option, with MG-284 output byte-identical.
- Answer-key separation and excerpt export sit in MG-1089 (13.R4 engineering H7).
- The source-register updates of rulings §50 (S883 full text, the libebur128 entry) go with MG-1140.
- Research builds nothing. The b64 draw script is a reference draft for the C++ tool, not a run tool.

### 7.4 How the owner's RC1 listening findings feed workflow, registry, arrangement and QA

**What is recorded today: nothing.** The O4 session has not taken place. It runs after protocol O ends and after the
quiet window, once MG-1140 exists (formerly PB-35, b22 PB-10). Manuscript slot L is empty by design (b7, b44 Q63), and the songwriter
guide row "Listen yourself" is open (b10 line 88). This file describes no finding. It fixes, ahead of time, where each
kind of recorded output goes. Each route uses process facts. A preference count never causes a change by itself.

| Recorded output (b5 §10) | Workflow | Registry | Arrangement | QA |
|---|---|---|---|---|
| Part A counts (O / F / no preference / not rated, side A, halves) | One labelled input to the Round 8 default question (s6 item 4, Q3: plan tokens, repairs, tool turns). The default changes only on completion and spend evidence, and the counts are quoted beside it as one listener's view. | None. | None. | Halves and side-A counts describe listener drift and position bias. They feed the 400 USD packet design (7.2), not a product change. |
| Part B garbage and weak lines (lane, build, batch, brief, seed, song sha256, flags `silent`, `no_notes`, `pad_seconds`) | Each garbage line becomes a T10 findings-backlog entry with its process-defect fields. If a mechanical cause is found (an empty part, a silent track, a truncated plan), it goes to engineering as a hand-off with file and line. Candidates: MG-1128 plan limit, MG-1101 final turn. | A garbage song made on a tools-on route leads to a check of its tool trace against the fixed subset (MG-1133). This is a hypothesis for the 400 USD study, not a registry change. | If weak or garbage excerpts cluster in one kind of section (b36 §4 section-at-start fields), that is logged as a hypothesis for the pop slice (OPP-13 groove, MG-1063..1068; OPP-15 motif-to-song). It is never a claim. | Each mechanical defect becomes a planted-defect candidate for the SMF oracle (MG-1037/1038, H3) and an acceptance test of the packet tool. A garbage song that passed every guard is reported as a guard gap, with its count. |
| LUFS flags, section match counts, timing fields | None. | None. | None. | Packet quality checks only. They show whether the next packet's rules (fade, level, start rule) need a dated ruling before the 400 USD session. |
| All of the above | The b25 §(2) wording, one listener, goes into T2 slot L and T11 "Listen yourself". | | | Process-defect lines go to the O report and T10. The key, log and sheet go to MidiGenesis-out (b5 §10 item 6). |

---

## 8. Research ledger options and a compact Spec Kit pilot

### 8.1 Options A, B and C (from b16 §2, §4-§6)

| | A: keep the separate research ledger as is | B: research features in `.autonomy/ledger.json` (RP lane, `mg_ledger`) | C: hybrid, research ledger v2 plus mirrored ids (recommended) |
|---|---|---|---|
| Pros | No engineering work. No writer contention. No build gate. The history (181 features, 210 events) stays one readable trail. | One tool, validator and report. Research pass is recorded with manifest, log sha256 and `source_revision`. Outside docs/, so 0 against the cap. One graph across MG and RP ids. | Same research boundary as A. A checkable close record (`spec_commit`, `closed_by` with sha256, `links`). Hand-offs checkable both ways (`source: RP-NNN`). No gates, no owner-review churn. 0 against the cap if hosted in `.autonomy/`. v1 history kept verbatim. |
| Cons | No validation: drift already seen (the 12-09 audit found unrecorded work). `done` is self-declared. Counts as a doc (research reaches 20 files), or is deleted under A9. Links to MG are prose only. | Gates and CTest apply: `record` needs a gate manifest, which research cannot run. `owner_review` and `feature-evidence` churn. Three writers (main, round8/integ, research/paper) on one JSON file. `r6_spec_frozen_at_gate` would freeze living research docs. Role boundary blurred. | Still two files and two id spaces. A path move touches about 40 live citing docs (historical citations stay). `.autonomy/` is engineering's folder, so placing the file there needs the owner's and engineering's OK. Until the check exists, v2 rules are kept by discipline. |
| Effort | None. | High: several Round 8 MG features and about 23 governance and ledger tests changed (b16 §6). | Low. Research: v2 schema note, new entries, one `git mv`, live readers re-pointed. Engineering: one small read-only check (E1) and one lint form (E2). |
| Migration risk | None now, but a collision with the A9 deletion and continued drift. | High: rewriting 181 records and 210 events into an engineering file, or splitting the trail. Bad merges can fail `governance.ledger_validator` and block a batch gate. | Low to medium: a path change for live readers only. v1 entries untouched. If D2 keeps `docs/lab/paper/`, research is at 20 files (total at most 39; target: under 40). |

Owner choices (b16 §8, b42 item 19, b29 D-10):
- D1: option C.
- D2: `.autonomy/research-ledger.json`, if engineering hosts it.
- D3: new research specs are branch-only (OD-R8-5) from the first R19 feature after Round 8 merges.
- Wording: "specs" in CLAUDE.md's research section means MG specs.

Engineering defers H8 (shared validator) with no id (13.R4). C needs only E1 and E2, after Round 8 merges.

### 8.2 Two kinds of "lighter" research Spec Kit

1. **Shorter content, same outputs (allowed today, no amendment).** All eight skills run in order with one commit
   each, in the canonical `specs/rp-NNN-…` folder. Data-model and quickstart get a one-line "not needed" when the task
   has no structured data. The research checklist items of b16 §3.3 are added. The saving is small: the rp-187 extras
   were 33 lines. Research recommends this and asks for nothing more.
2. **A compact artifact pilot (changes Spec Kit output; needs an owner amendment).** This is 13.R3's "consolidate
   repetitive artifact prose into one short spec record". Under steer 11.10 Q5, and CLAUDE.md's Spec Kit amendment of
   2026-12-09, any change to Spec Kit output needs a pilot **and a separate owner amendment**. The constitution's
   canonical-folder rule is reviewed at the same time. Research does not request it. If the owner wants it, these are
   the compact terms:

| Term | Rule |
|---|---|
| Authority | A dated owner amendment naming the pilot, its features and its end date. No agent starts it on advisor agreement. |
| Scope | One or two reversible doc-only RP features (for example R19-10, or one design memo). Excluded: prospective protocols, preregistration, measurement or analysis-rule changes, ledger migration, and anything mixed with engineering. |
| Eight skills | All eight run in order (specify, clarify, plan, checklist, tasks, analyze, implement, converge), each with a commit. No skill is merged, skipped or replaced by a script. |
| Canonical folders | One `specs/rp-NNN-slug/` folder per feature, on a branch under D3 if adopted. `spec_commit` keeps it reachable. No temporary or shared folders. |
| What may shrink | Boilerplate and empty template sections only, for example spec, plan and tasks prose merged into one short record inside the canonical folder. |
| What stays | Pinned inputs with commits. FR/SC checkable by reading files. A frozen-file list with sha256 before and after. The outcome-blind rule. The holdout prune. Primary sources. The no-fabricated-listening rule. Hand-offs with acceptance tests. A `closed_by` receipt. |
| Checklists | Generated, each item reviewed against spec and plan, all 100% ticked before analyze and before merge (`grep -c "\- \[ \]"` = 0), the b16 §3.3 items included. |
| Measure | Time per feature, missed acceptance criteria and review errors, against one full-weight feature of similar size. |
| Stop | Revert to full weight at once if traceability, a checklist safeguard or an acceptance check is weaker. Pilot records stay. |
| Exit | The owner decides from the measured comparison. A pilot alone changes no rule. |

---

## 9. Docs (G10): research's position on ChatGPT's compromise

### 9.1 The compromise

13.R3 §6 decision 4, option A, with §9 row G10/Q8:
- Keep the under-40 total target, research at 19 files and the nine authored manual files as initial owner
  constraints.
- Count protected, read, generated and README files by the approved rule, and report the raw count beside separate
  counts for active authored, immutable and generated files.
- If the target cannot be met without losing protected records, ask for a dated exception and never delete to hit a
  number.
- Run the count as a separate docs report or docs CI, never as a product gate.

Engineering recommends option A, and the 09:42 targets govern until the owner chooses (13.R4, D-11).

### 9.2 Research's position

- **Accept** the parts that touch research:
  - count by category;
  - never delete protected records or frozen bytes;
  - dated exception on conflict;
  - the count is a docs report, not a gate. This matches the 11.10 docs rule: no CMake target, no product gate.
- **Research end state: 19 files** (11 topics + 8 records), under b1 §3's two conditions:
  1. Rulings §26 item 3 covers the five sha256-pinned protocols. If it does not, the end state is 24.
  2. The five funding-trigger files retire after the 400 USD study, or earlier under b42 item 14.
  While the 400 USD study runs, research is at 24 files (39 total, at the cap). This is transitional and is to be
  reported, not hidden.
- **No position on the nine-file manual.** That is for the owner, engineering and the PM.
- **One counter.** 13.R3 §5 puts the R19 outputs in a new `r19-work/` folder. Research uses no new folder: outputs are
  working notes in `agents-1210b/` or edits to existing files. b1's scope (570 files) already lists b1-b13 with merge
targets; later notes such as this one need the same target line added by the lead. The MG-1099 merge
  map (executed under RP-194) deletes each note once its content has merged. No note becomes a permanent file, and no
  research agent deletes or moves anything.

### 9.3 Where each R19 output consolidates (derived from b1, b29 §3 and the task content)

"none" means no new text is owed: the output already exists, or the task is a duplicate. The target is where its
content lands.

| R19 | Target | R19 | Target | R19 | Target | R19 | Target |
|---|---|---|---|---|---|---|---|
| 01 | T5 (closeout row in T1) | 11 | T3 | 21 | T9, then record 8 once registered | 31 | T8 (b1) |
| 02 | T2 | 12 | T7 | 22 | T7 (dup of 12) | 32 | T9 |
| 03 | T10 (dup of 18) | 13 | T7 (dup of 12) | 23 | T8 (b16), ledger note in T1 | 33 | T8 |
| 04 | T5 | 14 | T8 (b1) | 24 | T5 (counts) and T2 slot L | 34 | T8 (dup of 29) |
| 05 | T9 (old design quoted) | 15 | T9 | 25 | T2 | 35 | T9 (dup of 32) |
| 06 | T9 | 16 | T9 | 26 | T3 | 36 | T8 |
| 07 | T9 | 17 | T2 limitations, T3 disclosures | 27 | T11 | 37 | none; executed by MG-1099 under RP-194, locator rows in T1 |
| 08 | T9 (b5 spec, per b1) | 18 | T10 | 28 | record 8 (draft in T9 until registered) | 38 | T10 (dup of 18) |
| 09 | T2 (reuse table) and T10 | 19 | T9 | 29 | T8 (summary), fixes into T9 | 39 | T9 and T1 |
| 10 | T4 (claim-matrix rows; outline unchanged) | 20 | T9 (dup of 07) | 30 | T9 backlog line, only after D-9 | 40 | T1 (dup of 39) |

Not derivable with certainty:
- R19-10: whether the claim matrix CSV is merged into T4 or kept as a T4 appendix depends on the a9 map row for
  `claim-evidence-matrix.csv`. This file assumes T4.
- R19-17: the split between T2 and T3 follows b7/b8 (disclosures to T3) and is the lead's call.
- R19-01: `x06-research-closeout-checklist.md` merges after X06, and its exact target is not named in b1.

---

## 11. Remaining disagreements with 13.R3, and questions for ChatGPT's 13.R5

### 11.1 Disagreements still open (revised 12-10 ~12:12 EST: D1-D4 aligned to part 4; D8 dropped, cadence settled by the owner; b84: D9 and D10 added)

Points settled by fact since 13.R3 are not repeated here. These are b29 C1, C2, C4, C6, C9 and C10, and engineering's
six corrections in 13.R4.

| # | 13.R3 position | Research position | Why it is still open |
|---|---|---|---|
| D1 | Primary: binary conjunction of completion and hard constraints. | **Agreed (revised 12-10, part 4).** The owner's complete-song question governs. The primary is a binary qualification endpoint with ten components, each checked independently of the product validator (part 4 §5). The b47 window share is at most a descriptive secondary. | Closed. Research's earlier window-share position (b19, b47) is withdrawn as the primary. |
| D2 | A candidate 23-tool registry subset. | **Revised.** Neither the 23-tool subset nor b47's frozen six-tool set works. The 23 tools break the 16-per-role and 20-per-request caps. b47's set does not exist under `--rich-tools no` (rv:2029, 2041-2044; fsw:396). The tool set is route-native and fixed from the lead's role bindings within the 16/20 caps, by a strict fixed-subset flag (MG-1133, FS-B: fixed tool subset, turn bound, brief inputs, plus the unallocated FS-D strict removal of `metrics_catalog` and `evaluate_*`), with no `evaluate_*` metric tools (part 4 §6). Wording: "in-process song tools". No MCP claim before MG-1135 passes, and never "Claude Code over MCP". | Open only on the exact list. The lead provides the part 4 §6.4 items. |
| D3 | 40 pilot / 300 evaluation / 60 contingency, n 60-150, at most one repair. | **Agreed on funding and n (part 4 §8-§9).** 40/300/60 with two arms. n is set from all-attempt cost, never from pilot outcomes: about 70-130 pairs at mid to low prices, and no-go at the high price. The repair count is not agreed: see D10. | Open: the expected precision must be stated in advance. Half-widths are about 0.08-0.13, and only differences near 0.15-0.20 are likely to be resolved. |
| D4 | One shared resource ceiling for both arms; cap stops count as failures. | **Agreed.** Under the owner's question, a song stopped at the equal ceiling did not deliver under equal resources, so it is a failure in both arms. b54 B1 is answered by the equal ceiling itself, set from both arms' all-attempt pilot cost, plus a pre-registered sensitivity that reports cap stops per arm. | Closed, subject to that sensitivity. |
| D5 | Request a compact doc-only artifact pilot. | Do not request one. Shorter content is allowed today. A compact-artifact pilot needs an 11.10 Q5 owner amendment (8.2). | The saving is small. The pilot carries traceability risk. |
| D6 | Outputs in a new `r19-work/` folder. | No new folder. Notes go in `agents-1210b/` and are deleted after merge (9.2). | Folder count and the A9 map. |
| D7 | Venue and artifact plan (R19-30) inside the plan. | Wait for the owner's publication decision (D-9). | Venue work before that decision presumes a submission. |
| D9 | 13.R4 item 3 (agreed direction): arms P, P+ and T (research v2, b19); "do the MCP tools improve full MIDI songs?" | Two arms (T vs a strong P+); plain P only as a 0 USD local side table (part 4 §8); wording "in-process song tools" (part 4 §4). This departs from 13.R4's own agreed direction. | Open: 13.R4 item 3 is dropped to two arms and reworded in the amendment, if accepted. |
| D10 | At most one repair (13.R3 §4). | Part 4 §2 row 7 and b75 v3 use 2 repairs after a failed attempt (the b47 F16 value). Part 3 T05 records the product's one repair turn; the fullsong harness allows 0..4 (FSW :310). | Open, not agreed. Either value is fixed before the pilot and equal across arms. |

### 11.2 Questions for ChatGPT's 13.R5 (point by point)

1. **Endpoint components (D1).** Do you accept the ten components of part 4 §5 as the binary qualification
   endpoint, each with its stated independent check, and the window share as a descriptive secondary only?
2. **Cap-stop sensitivity (D4).** Do you accept one equal ceiling with stops scored as failures, plus a pre-registered
   per-arm cap-stop count and a sensitivity that excludes capped pairs?
3. **Precision (D3).** Do you accept that the protocol states the expected half-widths (about 0.08-0.13) and the
   resolvable effect (about 0.15-0.20) before the pilot, with no result category in the abstract when the interval
   includes 0?
4. **Tools (D2).** Do you accept a route-native tool set fixed from the lead's role bindings within the 16/20 caps, with
   no `evaluate_*` metric tools and the wording "in-process song tools", and MG-1135 parity as a precondition only for
   any MCP wording?
5. **Listening (section 7).** Do you accept the optional owner-only appendix as specified in 7.2 (T vs P+ pairs,
   "conditional on both songs passing", new seeds, counts only, outside the primary), with O07 removed by forward
   amendment?
6. **Ledger and Spec Kit (section 8).** Do you accept option C with no compact-artifact pilot? Or, if you still want
   the pilot, do you accept the terms in 8.2 and that the owner's amendment comes first?
7. **Docs (section 9).** Do you accept the per-task targets in 9.3, research at 19 files with 24 while the 400 USD
   study runs, and no `r19-work/` folder?
8. **Arms and wording (D9).** Do you accept dropping arm P (kept only as a 0 USD local side table) and rewording 13.R4
   item 3 to two arms and "in-process song tools"?
9. **Repairs (D10).** 13.R3 says at most one repair; research's drafts use 2. Which count should the protocol fix before
   the pilot, equal across arms?
