# X06: research's closeout checklist for RC1 (research, 2026-12-09)

Refreshed on 2026-12-09 at about 20:30 EST, on `research/paper` at 6154a8f17. This is the single list research works
through from the end of the RC1 runs (Sat 2026-12-12 23:59 EST) to the X06 closeout. Items 1-3 start inside the run
window, because later items need them.

Round 8's first merge into main waits for the "Experiments done gate" (section below; owner via PM, 2026-12-09). It
no longer waits for X06. X06 still closes the RC1 record. The documentation cut comes after X06
(doc-cut-decision-packet.md, answer sheet).

Earlier: Round 8's first merge into main waits for X06 (owner, Q-R8-1, 2026-12-09 16:47 EST: "After X06
(Recommended)").

It is a plan. It changes no ledger, registration, deviation row, spec, protocol or MG/RP id. No run output was read to
write it, and it states or predicts no RC1 outcome. out/, the holdout, its backup and the private results repository
were not opened or searched.

## Experiments done gate (2026-12-09)

Owner, relayed verbatim by the PM on 2026-12-09: "round8 can merge into main after the experiments are done, while
the midi run is happening. so focus on finishing the epxeriments plan and completing those runs first, so we can
merge ronud8 into main and start gating again". For the first Round 8 merge into main, this replaces the wait for
X06 (Q-R8-1) given as the "Earlier:" line above. X06 itself still closes the RC1 record.

New paid-lane order: RP-031 stage 2; then supplement blocks R-1..R-6 back to back, with no MIDI block between them;
then the quiet window (the five quiet entries E06, E29, E41, E46 and E49 in one gap with no paid line in flight);
then MIDI M0-M5, leftover and reserve. The 35 non-quiet offline entries run beside the evidence lane.

Research's definition of "experiments done". All five hold before main changes:

1. Stage 2, R-1..R-6 and all 40 RC1 offline entries are recorded.
2. Every evidence block-end commit and offline record is saved to MidiGenesis-out with its sha256 index, and a
   holdout path check returns 0.
3. An evidence spend snapshot exists: `spend-total` plus the wire-log sum per evidence line.
4. A custody snapshot exists: the bin-root against cddd8b152, and every evidence run folder against its MANIFEST.
5. Research's written verdict exists on a named SHA (template T6 in BLK).

Gates:

- No merge, gate or build inside the quiet window.
- Reproduction steps use only 3190b5597, the bin-root and the stored outputs. Never main.
- No Round 8 build or gate writes into the bin-root.
- A reserve build rebuilt after the merge is a new binary. Its sha256 and source commit are recorded, and it is
  labelled "unfrozen build <sha>, MIDI lane".
- A deviation row for this order is proposed to the owner. It is not yet on main.

Merge column. Each row below now has a "Before R8 merge" column. "before" means the item must finish before the first
Round 8 merge into main: XC-01, XC-02a/b/c, XC-03, XC-06, the XC-10 custody snapshot, the XC-08 evidence-spend
snapshot, XC-04 and XC-05. "may follow" means it may follow, during MIDI and Round 8. For XC-08 and XC-10 only the
snapshot part is "before"; the rest of the item may follow. The verdict in item 5 cites the "before" items.

## Sources

| Key | File |
|---|---|
| DISC | [rc1-disclosure-register.md](rc1-disclosure-register.md): last three sections (start condition, superseded start condition, spending outside the evidence lines) |
| SPEND | [rc1-supplement-spend-plan.md](rc1-supplement-spend-plan.md) at 943095e2f (the frozen supplement protocol; blob sha256 0802454d...) |
| BLK | [rc1-supplement-block-checks.md](rc1-supplement-block-checks.md) (F1-F6, K01-K15, E1, E2, S1-S4, D1; status lines; messages) |
| CMD | [../paper/v2/rp031-stage1-commands.md](../paper/v2/rp031-stage1-commands.md): stage 2 guards, rulings, supplement record, hand-over order |
| TR | [../paper/technical-report.md](../paper/technical-report.md): section 7.2 fill rules; TR SLOT 7, 7.1, 7.2 |
| MS | [../paper/manuscript.md](../paper/manuscript.md): RC1 SLOT A-J and Table 11 (section 6.3) |
| EXP | [../paper/experiments.md](../paper/experiments.md): sections 5 (42 entries) and 6 (paid work, supplement, MIDI lane) |
| CUT | [doc-cut-decision-packet.md](doc-cut-decision-packet.md) (6 open owner questions; cut after X06) |
| README | [../paper/README.md](../paper/README.md) (11 files, read-only records, closeout record placeholder) |
| DEVm | `MSYS_NO_PATHCONV=1 git show main:docs/lab/paper/deviations.md`, items 32-37 (main at 6deba9dcf; research/paper has items 1-31 only) |
| RPT | [../paper/v2/rp031-report-v2.md](../paper/v2/rp031-report-v2.md) (re-pinned by fill-record deviation 003, 2026-12-11; skeleton, steps 1-17, tables T1-T8) |
| FS | [rev11-fill-sheets.md](rev11-fill-sheets.md) and [rc1-fill-crosswalk.md](rc1-fill-crosswalk.md) (44 sheets to slots) |
| REV11 | [rev11-limitations-register.md](rev11-limitations-register.md) |
| REV13 | [rev13-reproduction-plan.md](rev13-reproduction-plan.md) and [../paper/v2/reproduction-rules.md](../paper/v2/reproduction-rules.md) |
| R8 | Round 8 master plan, section 2.1, gates X01-X06 (`origin/round8/refactor`) |

## How to read the items

- Each item has: the step, its input (a file, or the lead's report), its pass condition, who acts, and what is
  blocked until it passes.
- Items are in dependency order. No item needs a later one. Ids are not always in table order: in section C the
  reproduction steps run XC-19 (step W), then XC-17 (Linux), then XC-32 (macOS), as the owner ordered on
  2026-12-09 (REV13 "Order 2026-12-09").
- "Lead" is the engineering lead session that runs every paid and offline line. "PM" is the coordinating session.
  Owner answers come through the PM, verbatim, with the EST time.
- State is one of: done (commit), partial (what exists, what is left), or open.
- Values come only from verified result files, wire logs, manifests, `spend-total` and the operator log.

## Done tonight (before the runs end)

These were items of the earlier version. They need no further work except where a later item says so.

| Old id | What | Commit |
|---|---|---|
| XR-01 | RPT section 2 pins filled | c0727899d |
| XR-02 | RP-031 pre-analysis rulings | 15883d90a; c0727899d (variance block); dd710290c (undefined key); fcb838c67 (truncated answers); copied into RPT b73c8de7f |
| XR-05 | REV-11 fill sheets (44) | a5ea7a526; disclosures and guards carried in d0ab9a35c |
| XR-06 | Slot feed map: 44 sheets to 26 slot units, with sources for the 9 unfilled slots | 455aed9b3 |
| XR-07 | REV-06 reframe | bc2552cc3 |
| XR-08 | Track C1 | c094637f9, 32c168faf (ledger cites run 185826Z, not 200610Z: carried to item 28) |
| XR-27 | REV-16 split | febaab8dd, 354e86c4b, b2b39e3dc |
| XR-29 | REV-17 delta fixes 1-11 and C05/C20 edits | 738e97a45 |
| XR-31 | Goldens second pass (66/66 agree) | 2150399d7 |
| - | Disclosure register (42 entries) | 8aee0a64e |
| - | Offline start condition and its supersession | e1dd752f3, 613836556 |
| - | MIDI-lane and unfrozen-build disclosure lines | 12cb97f8d |
| - | Supplement protocol frozen; sha256 recorded; hand-over order recorded | 943095e2f; fe52db931; 791c068f9 |
| - | Supplement per-block check list | 312d14308 |
| - | TR 7.2 fill rules (17 contrasts) | 741f97b05 |
| - | RC1 fill fixes (neutral wording, Holm m = 17 step, Table 11 rows 22, 23, 25) | 80cbdef5a |
| - | experiments.md sections 5-6 merged; start line fixed | 88ef63c85; d0266fbfe |
| - | Paper README | 2fe6e2583 |
| - | reviews.md merge; findings backlog FB-070..078 | e945fd0a0; cb8aa9804 |
| - | Doc-cut packet refreshed | 6154a8f17 |

## A. Inside the run window (until Sat 2026-12-12 23:59 EST)

| ID | Step | Input | Pass condition | Who | Blocked until done | State | Before R8 merge |
|---|---|---|---|---|---|---|---|
| XC-01 | Send "research quiet" before the quiet window for E06, E29, E41, E46 and E49, then E15 attempt 4 (Sunday 2026-12-13; rulings §37). Research stops every command it runs on the machine (no hashing, no `find`, no ctest, no build token) and has no research agent running. It sends "research quiet" with the EST time to the lead and PM. It stays quiet until the lead reports the window closed. | The lead's "R-6 ended" line (R-6's "lock free" line, no paid line in flight; BLK 7.0 step 5). Earlier (before 2026-12-09): "The lead's report that a hand-over gap is coming (the last side's "lock free" line, no paid line in flight)." DISC "Superseded start condition"; CMD hand-over order; EXP 5.4. | The message exists with its time. The lead's window opens after it. Research ran nothing between the message and the lead's "window closed" report. | Research sends; lead opens and closes the window | The quiet window and its five entries. BLK K14 for every block. The quiet-window disclosure line (XC-23). | open | before |
| XC-02a | Stage 2 close check, under the CMD stage 2 guards. | The lead's stage 2 evidence: every line with rc and time; result.json `checkpoint` summaries; C2 per line; room lines before each C and C2 brief; `spend-total` after. | A+B replayed 23, D replayed 60, refused 0. C2 ok on every line. rc 0, or rc 3 only under the 1386e257b rule. Room rule logged before every C and C2 brief. Cap 499.00 on every line. Nothing resent. Reserved 0 after the last line. | Research checks; lead runs | F1 (S0) and so every supplement block. | open | before |
| XC-02b | Fit log before R-1: F1-F6 of BLK section 1. | XC-02a's `spend-total`; SPEND §3 and §4; the lead's R-1 to R-6 lines. | S0, R0 = min(370.00, 499.00 - S0), CAPS = S0 + R0 (at most 499.00), the included ranks and the allocations are logged before the first R-1 call. Protocol cited at 943095e2f, blob 0802454d.... "Lines checked" sent to the lead and PM. | Research checks; lead logs | R-1. | open (check list ready, 312d14308) | before |
| XC-02c | Per-block checks, R-1 to R-6: K01-K15 for every block, plus E1, E2 (R-2, R-4), S1-S3 (R-3, R-4, R-6), S4 (R-4) and D1 (R-5). One status line per block (BLK section 6). | The lead's per-block evidence (BLK section 4). Research's own hashes from BLK section 5 commands, run only inside `rc1-supp/<block>` and `rc1-supp/songs` (ruling 3), never in a quiet window. | Each included block has a PASS line with n of n checks (15, 17, 18, 21, 16, 18), or a STOP message. A block cut by the fit log or a stop is listed as not run with its reason. Research read no music outcome (K15). | Research checks; lead runs | The next research block (R-k+1), and after R-6 the quiet window. On a K07 or K08 failure no next block starts. Earlier (before 2026-12-09): "On a K07 or K08 failure, the next M-k too." XC-03. | open | before |
| XC-03 | Released-room report. After research's last evidence line ends, research reports the room it releases on the research share and says that its last evidence line has ended. | The lead's `spend-total` after the last research block (spent and reserved per share); the last XC-02c status line. | The message names the end time of the last evidence line, research spent and reserved, and the room = 499.00 - spent - reserved. The figures equal `spend-total`. Reserved is 0. Every included block has a status line. Sent to the lead and PM with the time. | Research | MIDI-lane batches on the leftover research share (DEVm item 37, part 1). The unfrozen build's reserve spend (item 37, part 2), unless the lead has first shown on a mock or dry run that it leaves the frozen guard's totals and replay checks unchanged. | open | before |

## B. Right after the window

| ID | Step | Input | Pass condition | Who | Blocked until done | State | Before R8 merge |
|---|---|---|---|---|---|---|---|
| XC-04 | Merge main into `research/paper` (old XR-28). Then re-read `deviations.md` and `v2/deviation-log.md` on the branch. | Main between gates (the lead confirms no gate runs). DEVm. | One merge commit, no conflict left. Items 32-37 are byte-equal to main. Any item after 37 is listed for XC-11, XC-20 and XC-22. | Research | XC-05, XC-11, XC-20, XC-22. | open (main is 27 commits ahead; items 32-37 are on main only) | before |
| XC-05 | Governance and docs tests on the merged branch, through the build token, at below-normal priority, only after the runs: `cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DMODE=try -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8"`. | The XC-04 merge commit. The Release build tree of this worktree. | rc 0 and every selected test passes. The log is newer than the merge commit. A token refusal (rc 2) means "not run", never a pass. | Research | Asking the lead to merge `research/paper` into main. Any later edit to a governed or generated file. | open | before |

## C. Verification and records (after the window; values from verified files only)

| ID | Step | Input | Pass condition | Who | Blocked until done | State | Before R8 merge |
|---|---|---|---|---|---|---|---|
| XC-06 | Before-window custody, per window (old XR-09). | The operator log: the bin-root compare against manifest cddd8b152 (46 files), the Qt listing (C3) before each paid window, freeze-env. | One compare per window: 46 of 46 equal, 0 extra, 0 missing; Qt listing and freeze-env equal. Quiet-window entries show no Round 8 agent, gate, build or paid line. Any difference makes later runs not_run / provenance_mismatch or environment_mismatch. | Lead (operator) records; research verifies | XC-09, XC-12. | open | before |
| XC-07 | C2 provenance, line by line (old XR-10). Paid lines: requested and served ids equal `claude-opus-5-5`; `--effort` and `--timeout 600` as registered. Offline entries: every call names the frozen release program; argv, order and count match the plan listing. | Each paid line's result.json and wire log (RP-031, stage 2, R-1 to R-6); each offline entry's run manifest. | Every line and entry has a row with pass or provenance_mismatch. A mismatch marks that run not_run / provenance_mismatch, failed under ITT. No blank row. | Research | XC-09, XC-13. | partial (RPT section 3 shell) | may follow, during MIDI and Round 8 |
| XC-08 | Close the spend record (old XR-11). `RV spend-total` once after the last paid line. Sum the wire logs per evidence line (RP-031, stage 2, each R-k) and per share. MIDI-lane spend is kept apart. | The last paid line's end; the wire logs. | Wire-log totals equal the recorded totals as decimal strings. Research share at most 499.00 for evidence lines; RP-031 inside its 40 USD; supplement inside CAPS. No spend after the hard stop. RC1 spend is given per evidence line, with no MIDI-lane cost in it (DISC line 1). | Research; PM confirms | XC-09, XC-13. | open | before: the evidence-spend snapshot (gate item 3); the rest may follow, during MIDI and Round 8 |
| XC-09 | Run inventory (old XR-12, R8 X01, REV-11 blocker). Planned, attempted, valid, failed, refused, skipped, not_run and not_estimable per entry, per paid cell and per supplement block. Includes E43 and E63 (registered not_run), E32 part 2, E31's declared not-estimable primary, the step 1 connect line, the P011 plan refusal, and S0, R0 and the included ranks. | XC-06, XC-07, XC-08; the operator log; all entries ended. | Every planned unit has exactly one status. Attempt counts equal the operator log. Every refusal names its reason code. No hidden retry. EXP 5.3, 6.3 and the 6.5 outcome table are filled; their totals rows add up. | Research; PM checks against the operator log | XC-10, XC-13, XC-14, XC-20 (SLOT A, C, H). | partial (EXP shells 88ef63c85) | may follow, during MIDI and Round 8 |
| XC-10 | Custody at the end (old XR-13). The custody copy of the bin-root against cddd8b152; every run folder's MANIFEST.sha256 and index.csv; the MidiGenesis-out commit that holds them. Also the unfrozen-build check: every RC1 operator line's binary sha256 matches cddd8b152, and the unfrozen binary sits outside the frozen bin-root (DISC provenance conditions). | XC-09; all outputs pushed by the lead (R8 X02). | 46 of 46 equal. Every folder equals its manifest and index. No RC1 line ran the unfrozen build. Only paths and hashes are in this repository. Any mismatch stops the analysis and goes to the PM at once. | Research verifies; lead pushes | XC-12, XC-13, XC-14, XC-19, XC-17, XC-32. | open | before: the custody snapshot (gate item 4); the rest may follow, during MIDI and Round 8 |
| XC-11 | Deviation and ruling review (old XR-14). Items 32-37 and any later item; RP-031 rulings R0-R10 and the supplement rulings (BLK rulings 1-5, CMD correction note). Each ruling's commit time is before its first affected call. Deviation item 26's open D items sit beside their entries. | XC-04; XC-09 (attempt times). | Every ruling is a dated deviation item or a disclosed procedure note, with its commit. No row was edited. Each ruling predates its first affected call. | Research | XC-13, XC-14, XC-22. | partial (RPT section 8; R1 and R2 times checked) | may follow, during MIDI and Round 8 |
| XC-12 | Closeout pipeline (old XR-15; MAT order item 6): MG-820 claim table (Holm once per family, m = 17, not-run members counted with p = 1), MG-821 tables, MG-823, MG-824, MG-826, MG-827. E39 after its primaries, E26 last. | All offline entries ended; XC-06; XC-10. | Each step has a run folder, a manifest, and a pass or a recorded failure. Research recomputes the hashes. | Lead (operator) runs; research verifies | XC-14, XC-15, XC-19, XC-17, XC-32. | outputs verified 2026-12-12 (rulings §193; RUN-FILES.sha256 25d43045... after three note rows were added): MG-820, 821, 824 ran; 823, 826, 827 not run. Open: MG-821 numbers against the papers (xc25-review.md), commit in MidiGenesis-out | may follow, during MIDI and Round 8 |
| XC-13 | RP-031, stage 2 and supplement report (old XR-16). First the 0 USD offline steps on the frozen build: arm D ranking, R-5 rank (D1), arm R, realisation at engine seeds 1-5. Then RPT steps 1-17 and T1-T8. Supplement blocks are reported apart, descriptive only (SPEND 2.2 and 2.3). | XC-07 to XC-11; CMD rulings. | Every table filled or marked not run with its reason. Registered Holm m = 3 reported as exploratory; nothing from the supplement joins it. No prompt or answer text. The "SKELETON" line replaced. The report's sha256 recorded. | Lead runs the offline steps; research writes | XC-20 (SLOT G), XC-24. | offline steps done 15:03 EST, 15,982 files verified (XC13-FILES.sha256 66366852..., rulings §194). Open: outcome sentences fixed first, then tables and tests | may follow, during MIDI and Round 8 |
| XC-14 | Limitations register and fill sheets (old XR-17, REV-11 blocker). All 42 entries: status, effective n, shrink counts, MDE for contrasts, deviation items, the pre-run disclosure sentence, and for E10, E15 and E59 the guard fields (computed yes/no; agrees yes/no). | FS; XC-09 to XC-12. | 42 of 42 filled from verified result files. E43, E63: registered not_run, confirmed from the run list. E31 primary: as the result file says. E32 part 2: not run. Each value cites its result file hash. | Research | XC-15, XC-20 (SLOT C-F, H, J). | partial (sheets ready) | may follow, during MIDI and Round 8 |
| XC-15 | TR section 7.2: historical grades of the 17 contrasts, under the TR 7.2 fill rules. Holm order E02 ... E63; p = 1 for not-run, not-estimable and fallback members; E08 in two parts; row fields as listed. | XC-12 (R6-242 family table); XC-14; E39 and E26 results. | 17 rows. Each Holm value recomputed by the FS step 1.7 and equal to the family table. Only the verb forms of TR 7.2. No grade in the manuscript main text. | Research | XC-20 (SLOT E points here). | partial (rules 741f97b05) | may follow, during MIDI and Round 8 |
| XC-16 | Track A route decision (old XR-03). Decided: the owner, relayed verbatim by the PM on 2026-12-09: "reproduce the results with linux on wsl on this machine for track a". Track A is the Linux run under WSL2 on the evidence PC (old Track B); Track B is retired; A-ind stays not done. | The owner's words; REV13 "Owner route 2026-12-09". | One dated row with the owner's words in the deviation record on main, appended by the lead, before any XC-17 output. (Step W in XC-19 needs its own row.) | Owner via PM (decided); lead appends the row (sent to the lead about 20:28 EST) | XC-17. | done: row on main at 8d24fd057 (item 38 / row 37) | done |
| XC-19 | Step W, the first reproduction step (order 2026-12-09, owner via PM: "ok first reporduce on windows, then on linux, then on macos"). Label: "same-host recomputation (Windows, same frozen binaries)". Recompute every reported RC1 number from the stored outputs with the frozen bin-root binaries (cddd8b152, checked first). Inputs as A-L2: the 40 offline entries, the RP-031 stages and R-1 to R-6 (paid part after research's last evidence line). Zero paid calls. Replaces the "Windows recompute check (diagnostic)" (superseded 2026-12-09). Commands in `trackA-commands.md`. | W's own deviation row on main (pending owner approval and the lead's append); XC-10; XC-12; window closed. | Exact equality on every compared value; no tolerance. Per entry: reproduced, or failed with one cause. Labelled as a same-host repeatability check, never "independent". Never pooled with the record. `spend-total` unchanged and no new wire-log line. | Lead runs; research compares and reviews | XC-17 (no Linux leg runs before W is complete and reviewed), XC-20. | open (row pending; waits for the window) | may follow, during MIDI and Round 8 |
| XC-17 | Reproduction Track A, Linux under WSL2 on the evidence PC, same commit 3190b5597, no patches (old XR-18 and XR-19). Build step (old XC-18): the lead builds 3190b5597 with the Linux GCC or Clang preset, no patch. Then A-L1 dev fixtures; A-L2 recompute from the stored outputs of the 40 offline entries, the RP-031 stages and R-1 to R-6 (paid part after research's last evidence line); A-L3 re-execution of the offline entries only; in that order. MIDI lane and holdout excluded. Commands in `trackA-commands.md`. Zero paid. The build may happen earlier, outside the quiet window and outside E13 and E26; no leg runs before XC-19 is reviewed. | XC-16 row on main; XC-19 complete and reviewed by research; XC-10; XC-12; window closed; the Linux build. | REV13 section 4 tolerances, fixed before any output. A needed patch makes every leg "not reproduced (platform patch needed)". Per entry: reproduced, within tolerance, failed (one cause) or not reproduced (reason). Labelled "same host, same commit, alternate OS and toolchain"; never "independent". Never pooled with the record or with W. `spend-total` unchanged and no new wire-log line. | Lead builds and runs; research compares and writes `v2/reproduction-A.md` | XC-32 (no macOS leg runs before the Linux legs are reviewed), XC-20. | open | may follow, during MIDI and Round 8 |
| XC-18 | Merged into XC-17 as its build step (2026-12-09). Owner: the lead. | - | - | Lead | - | merged into XC-17 | merged into XC-17; may follow, during MIDI and Round 8 |
| XC-32 | macOS step, the new A-ind. Label: "A-ind (macOS arm64): independent host, cross-platform, same project team". Build 3190b5597 unpatched with macos-appleclang-release; a needed patch makes every leg "not reproduced (platform patch needed)". Legs M-L1, M-L2, M-L3, with the input sets of A-L1, A-L2, A-L3, in that order. Zero paid; MIDI lane and holdout excluded. Custody after reproduction (old XR-20) sits here, as the last step: every record folder equals its manifest again after XC-19, XC-17 and this step. | Its own deviation row on main: done at cb74b0013 (item 39 / row 38, byte-checked); XC-17 legs reviewed by research; the cross-architecture tolerances written in REV13 or reproduction-rules.md before any M-leg output. | Cross-architecture tolerances, fixed before any output. Per entry: reproduced, within tolerance, failed (one cause) or not reproduced (reason). Never pooled with the record, W or Linux. Custody: every folder equals its manifest; zero paid confirmed; any change goes to the PM at once. | Mac session builds and runs (through the PM); research compares, writes its report and verifies custody | XC-20. | open (row on main) | may follow, during MIDI and Round 8 |

## D. Slot fills

| ID | Step | Input | Pass condition | Who | Blocked until done | State | Before R8 merge |
|---|---|---|---|---|---|---|---|
| XC-20 | Fill MS SLOT A-H and J, and TR SLOT 7 and 7.1 (old XR-22). SLOT A from XC-09 counts; B from the freeze record, operator log and XC-06; C from XC-09; D, E, F, H from XC-14 (E with MDE and both p forms; grades stay in TR 7.2); G from XC-13, citing items 32-37; J from new deviation items and status reasons. Reproducibility text uses only the track labels of Track C1, XC-19 (step W, same-host repeatability, never "independent"), XC-17 and XC-32, reported in that order. | FS cross-walk; XC-04; XC-09 to XC-19; XC-32. | No slot left empty. Every number traces to a result file hash or a closeout-record row. Denominators and null or negative findings stated. Labels and verb rules of MS section 1 hold. No "reproduced" without a track label. | Research | XC-21, XC-22, XC-25. | open | may follow, during MIDI and Round 8 |
| XC-21 | Fill MS SLOT I (one sentence per pipeline step), only after C-H. | XC-20; cross-walk 4.5 grouping. | Six sentences, each pointing to a filled slot. No claim beyond those slots. | Research | XC-25. | open | may follow, during MIDI and Round 8 |

## E. Disclosure lines

| ID | Step | Input | Pass condition | Who | Blocked until done | State | Before R8 merge |
|---|---|---|---|---|---|---|---|
| XC-22 | MS Table 11 (old XR-30): add rows 36 and 37, and a row for each item after 37, each with its slot. Replace the "new" placeholder. Update the MS 4.5 summary. | XC-04; XC-11; XC-20 (the slot each row sits beside). | One row per item 22, 23 and 25 to the last item on main. Each row matches its item in substance. No row cites an unnumbered log row. | Research | XC-25, XC-27. | partial (rows 22-35 in 80cbdef5a and 738e97a45) | may follow, during MIDI and Round 8 |
| XC-23 | Run-condition disclosure lines into the operator record, the K-QW sheets, EXP 5.4 and 6.5-6.6, and RPT: the quiet-window line (DISC, with the "beside the paid MIDI lane" last sentence; a broken window disclosed, never rerun); MIDI-lane lines 1 and 2 (DISC "Spending outside"); the supplement disclosure sentences (SPEND 2.2, 2.3); the K-QW cut counts. | XC-01; XC-03; XC-09; XC-10; the lead's window log. | Each line appears once, worded as committed, beside the entries or blocks it covers. A line that does not apply is marked "not applicable" with a reason, never dropped silently. | Research | XC-25, XC-28. | partial (texts committed: 613836556, 12cb97f8d, 943095e2f) | may follow, during MIDI and Round 8 |

## F. Closeout (X06)

| ID | Step | Input | Pass condition | Who | Blocked until done | State | Before R8 merge |
|---|---|---|---|---|---|---|---|
| XC-24 | Candidate-study register (old XR-21, REV-14 blocker): RC1 cost per cell from RPT T7; supplement block costs as context only. | XC-13; XC-14. | Every candidate has a measured RC1 cost per unit or "no RC1 measure". No RC1 outcome pooled as confirmatory. | Research | XC-28. | partial (254e1ea0c, cabef1cf8) | may follow, during MIDI and Round 8 |
| XC-25 | REV-17 rerun on the filled text (old XR-23), including the Okuda and Jo Zenodo id and REV18 2.1-e. | XC-20 to XC-23. | Every finding has a disposition. No open blocker or major. | Research | XC-27, XC-28. | open (pre-step 8b0f62aa0) | may follow, during MIDI and Round 8 |
| XC-26 | Record the doc-cut owner decisions (old XR-04): CUT questions Q1-Q3 and Q5-Q7 (decision 4 settled by the facts; counting rule settled). | CUT answer sheet, sent through the PM. | Each answer recorded in MAP section 4 verbatim with its time, or parked with the stated default. No move or delete before its decision. | Owner via PM; research drafts and records | XC-27 (decision 5), XC-30, XC-31. | partial (packet 6154a8f17; 6 answers open) | may follow, during MIDI and Round 8 |
| XC-27 | Artifact and rights check (old XR-24, R8 X04). Every cited path resolves by path or by locator SHA; REV-15 rules hold. | XC-22; XC-25; XC-26 decision 5. | Every cited path resolves at a named commit. No REV-15 rule broken. | Research; PM checks | XC-28. | partial (manifest c758d0b28; README 2fe6e2583) | may follow, during MIDI and Round 8 |
| XC-28 | Owner disposition packet (old XR-25, R8 X06): unresolved attempts, costs and eligibility; holdout skips (E43, E63, MG-776); the Track C1 ledger gap (run 185826Z vs 200610Z); any parked CUT decision; reviews.md open items. | XC-06 to XC-27. | Each open item has an owner disposition relayed by the PM with the time. | Owner via PM; research drafts | XC-29. | partial (inputs e945fd0a0, cb8aa9804) | may follow, during MIDI and Round 8 |
| XC-29 | Closeout record and sign-off (old XR-26). Fill the README "RC1 closeout record": custody, spend, inventory, dispositions. Research verdict that REV-11, REV-06 and REV-14 are done and XC-01 to XC-28 and XC-32 are met or disposed. PM verdict separately. Owner signs X06. | XC-28. | Research and PM verdicts are separate texts on named commits. The owner's sign-off is quoted with its time. | Research, PM, owner | Round 8's first merge into main (Q-R8-1). XC-30, XC-31. | open | may follow, during MIDI and Round 8 (no longer blocks the first Round 8 merge; see the gate section) |

## G. Documentation cut (after X06)

| ID | Step | Input | Pass condition | Who | Blocked until done | State | Before R8 merge |
|---|---|---|---|---|---|---|---|
| XC-30 | Re-take the README locator SHAs (old XR-32): each row's SHA is the parent of its deletion commit. | XC-26 decision 5; each deletion commit. | Every row resolves with `git show <sha>:<path>`. No row still points at 51932a979 unless that is the true parent. | Research | Each deletion in XC-31. | open | may follow, during MIDI and Round 8 |
| XC-31 | Do the cut. Research: finalise package files 8-10, merge or delete the `research-review-audit/` files per the addendum, and fold this checklist and CUT into the README closeout section. Engineering: E17 move to `tests/fixtures/` (decision 1), any `repath.cpp` change, README folding into the testing volume. | XC-26; XC-29; XC-30. | Count by the owner's rule is at most 39. The 25 registration paths and the owner-list files are untouched. Every locator row resolves. | Research (research files); lead in Round 8 (engineering files) | Nothing in X06; it closes the RC1 record. | open | may follow, during MIDI and Round 8 |

## H. Decisions recorded 2026-12-09 (tonight)

| ID | Step | Input | Pass condition | Who | Blocked until done | State | Before R8 merge |
|---|---|---|---|---|---|---|---|
| XC-33 | DOC-V11 (steer 11.10 Q9). Research originals stay research-owned. The manual gets internal curated references only. Research writes the DOCMOD-15 wording when asked. | The Q9 answer (steer 11.10); DOC-V11. | No research original is moved into the manual or rewritten there. The manual cites research files only by internal curated reference. The DOCMOD-15 wording is research's text, committed with its sha, and written only on request. | Research (DOCMOD-15 wording, on request); lead (manual) | DOCMOD-15. | open (decided 2026-12-09; wording not yet asked for) | may follow, during MIDI and Round 8 |
| XC-34 | Spec folder retirement (Q6, Q8). No spec folder is retired before X06. Retirement needs an explicit amendment, reader migration and signed waves, starting with a zero-deletion pilot wave. Before any wave, research lists every live research path and hash pin. No deletion without joint research and owner authorization. | The Q6 and Q8 answers; research's list of live research paths and hash pins. | The list is committed before the first wave. The pilot wave deletes 0 files. Each wave is signed. Every deletion cites the joint research and owner authorization with its time. Nothing retired before XC-29. | Research (path and pin list; co-signs); owner (authorizes); lead (amendment, migration, waves) | Every spec-folder retirement wave. | open | may follow, during MIDI and Round 8 (no retirement before X06) |
| XC-35 | Doc-count recheck (Q7). Recheck the doc-count packet against "fewer than 40 standalone maintained documents outside the manual". | CUT (doc-cut-decision-packet.md); the Q7 answer. | The packet states the standalone maintained count outside the manual (below 40), the page count, the file count and the protected count, each at a named commit. | Research | XC-26, XC-31. | open | may follow, during MIDI and Round 8 |
| XC-36 | The 11 corpus entries. Deviation item 42 covers them (74acb434b; research byte-check PASS). The later rerun on the regenerated corpus is a backlog row (chore/r8-living-backlog 2df1d91f6). | Deviation item 42 at 74acb434b; the backlog row at 2df1d91f6. | Item 42 is cited beside each of the 11 entries in XC-14 and in MS Table 11 (XC-22). The rerun is reported apart and never pooled with the record. | Research; lead (rerun, from the backlog) | XC-14, XC-22. | partial (item 42 byte-checked PASS; rerun only a backlog row) | may follow, during MIDI and Round 8 |
| XC-37 | Offline execution-root disclosures: register addenda 28a1a91db, 3be1cd888, a56c25158 and 201714302 (DISC). The rc1-exec and rc1-exec2 worktrees are kept until the closeout. Then the lead removes them. | DISC; the four addenda. | Each addendum appears once, beside the entries it covers, in the XC-23 lines. Both worktrees exist until XC-29. After XC-29 the lead removes them and reports it. | Research (disclosures); lead (worktree removal) | XC-23; the worktree removal waits for XC-29. | partial (four addenda committed; worktrees kept) | may follow, during MIDI and Round 8 |
| XC-38 | Quiet window runs are E06, E29, E41, E46 and E49, then E15 attempt 4, on Sunday (six runs; rulings §37). Earlier list: E06, E29, E41, E46 and E49 (before that E41, E46 and E49). | The paid-lane order (gate section). | XC-01, XC-23 and BLK use this list of five. Earlier list: E41, E46 and E49. | Research | XC-01, XC-02c (K14), XC-23. | done (K14, T1, T5 and 7.0 step 6 fixed in the BLK "## Record" commit of 2026-12-10; earlier state: partial) | before (K14 is checked in XC-02c) |

## Old id to new id

XR-03 XC-16; XR-04 XC-26; XR-09 XC-06; XR-10 XC-07; XR-11 XC-08; XR-12 XC-09; XR-13 XC-10; XR-14 XC-11; XR-15 XC-12;
XR-16 XC-13; XR-17 XC-14; XR-18 XC-19 (now step W, run first); XR-19 XC-17 (old XC-18 merged in); XR-20 XC-32 (custody after reproduction, moved to the last step); XR-21 XC-24; XR-22 XC-20 and XC-21; XR-23 XC-25;
XR-24 XC-27; XR-25 XC-28; XR-26 XC-29; XR-28 XC-04; XR-30 XC-22; XR-32 XC-30. XR-01, 02, 05, 06, 07, 08, 27, 29 and
31 are done (table above). New: XC-01, XC-02a-c, XC-03, XC-05, XC-15, XC-23, XC-31, XC-32 (macOS step, 2026-12-09), XC-33 to XC-38 (section H, 2026-12-09). CUT's references to XR-04 and
XR-14/15 mean XC-26 and XC-11/XC-12.

## Counts

38 items (XC-01 to XC-38; XC-02 has three parts, 40 rows). 1 done (XC-16, row 8d24fd057), 15 partial, 21 open
(23 open rows), 1 merged into another item (XC-18). 9 earlier items done tonight. Updated 2026-12-09 for the owner's
Track A route (REV13 "Owner route 2026-12-09") and the owner's order W, Linux, macOS (REV13 "Order 2026-12-09"), and
for tonight's decisions in section H (XC-33 to XC-38).

Merge column (2026-12-09, "Experiments done gate"). 11 rows "before" the first Round 8 merge: XC-01, XC-02a, XC-02b,
XC-02c, XC-03, XC-04, XC-05, XC-06, the snapshot parts of XC-08 and XC-10, and XC-38 (the K14 list). 10 are open and
XC-38 is done (2026-12-10). 1 row done (XC-16). 28 rows "may follow", during MIDI and Round 8. The gate has 5 conditions;
condition 5 is research's verdict (BLK T6), which cites the "before" rows. The first Round 8 merge waits for the gate,
not for X06 (XC-29).

Earlier (before section H): 32 items, 34 rows; 1 done, 12 partial, 18 open (20 open rows), 1 merged; 10 rows
"before", all open; 23 rows "may follow".

Earlier: the counts paragraph above stood alone, and the first Round 8 merge waited for XC-29 (X06 sign-off,
Q-R8-1).

## Gaps (no clear owner or input)

- XC-01: the gap is now fixed by the order: right after R-6. The signal is the lead's "R-6 ended"; research then
  stops its agents and sends "research quiet" with its sha (BLK 7.0 step 5, T1). Still open: no committed format for
  the lead's "window closed" report beyond BLK T5's acknowledgement. Earlier: "no committed signal names who picks
  the hand-over gap, or how the lead reports the window closed."
- XC-03: template committed as BLK T4, sent after R-6's T3 and before "research quiet". Earlier: "no committed
  template for the released-room message; this list defines its fields."
- Experiments done gate: the verdict template is BLK T6. No committed record names who confirms to the lead that the
  gate is met before the first Round 8 merge (research's reading: the PM relays T6). The deviation row for the new
  order is proposed to the owner, not yet on main.
- Experiments done gate, item 1: the 35 non-quiet offline entries run beside the evidence lane, with no set end time.
  The gate cannot close until all 40 offline entries are recorded.
- BLK T2 shows S0 as research spent plus the whole ring's printed reserved. F1 says "research spent + reserved". They
  agree when the ring's reserved is 0 after stage 2 (nothing in flight). F1 is unchanged; research reports any
  difference to the PM.
- XC-05: needs a current Release build tree in this worktree; the list does not name who refreshes it.
- XC-13: engine seeds 6-10 (SPEND 2.6, "maybe", 0 USD) have no one named to decide whether they run.
- XC-17: the Linux build of 3190b5597 has an owner (the lead) but no date yet.
- XC-32: row on main at cb74b0013. XC-19: row on main at eaaf3d76d (item 40 / row 39); nothing in either step runs before its row is on
  main.
- XC-32: the cross-architecture tolerance values are not written yet. Who runs the Mac legs (the Mac session through
  the PM) is research's reading, not a recorded assignment.

## Rules for every item

- Values come only from verified result files, wire logs, manifests, `spend-total` and the operator log. Nothing is
  predicted.
- The run of record is never overwritten or re-graded. Reproduction failures are findings beside the entry.
- Research reads no music outcome during the window (BLK K15). It hashes and lists files only.
- No search under out/. Nothing in out/r6-holdout or its backup is ever opened.
- No new MG or RP id from this list. Owner approvals are relayed by the PM, verbatim, with the time.

## Owners for the steps without one (research ruling, 2026-12-09)

- XC-01: research picks the hand-over gap for the quiet window and sends "research quiet" with its sha to the lead and
  PM; the lead replies "window closed" with the time once E06, E29, E41, E46 and E49 have ended.
- XC-03: research sends the released-room report in the fields this list defines.
- XC-05: research re-configures its own worktree build tree (`cmake --preset windows-msvc`) after the merge, then runs
  the gov/docs ctest through the test token in try mode. It uses no gate, slot or bin-root binary.
- XC-13: research decides on the optional 0 USD engine seeds 6-10 after R-6 has ended. The lead runs them if adopted.
- XC-18 (superseded 2026-12-09): the lead builds 3190b5597 on Linux under WSL2, as the build step of XC-17. Research
  does not build.
- XC-16 (decided 2026-12-09): the owner's route is Linux under WSL2 for Track A. The lead's row is on main at
  8d24fd057; nothing in XC-17 ran before it.
- XC-19 (step W, 2026-12-09; supersedes the "Windows diagnostic" line): the lead runs it after the window, once its
  row is on main; research reviews it before any Linux leg runs.
- XC-32 (macOS, 2026-12-09): runs after research has reviewed the Linux legs, once its row is on main.

## Change log

- 2026-12-09 (research, tonight's decisions): new section H with XC-33 (DOC-V11, steer 11.10 Q9: research originals
  stay research-owned; manual gets internal curated references; DOCMOD-15 wording on request), XC-34 (Q6/Q8: no spec
  folder retired before X06; amendment, reader migration, signed waves, zero-deletion pilot; research path and pin
  list first; joint research and owner authorization), XC-35 (Q7: doc-count recheck against fewer than 40 with page,
  file and protected counts), XC-36 (11 corpus entries: deviation item 42 at 74acb434b, byte-check PASS; rerun as
  backlog row 2df1d91f6), XC-37 (offline execution-root addenda 28a1a91db, 3be1cd888, a56c25158, 201714302;
  rc1-exec and rc1-exec2 kept until the closeout, then removed by the lead) and XC-38 (quiet window E06, E29, E41,
  E46, E49; BLK K14 still names three). Counts, merge column and the old-to-new id line updated; earlier counts kept.

- 2026-12-12 ~13:45 EST (research lead): experiments ended early by owner declaration (~13:20, ruling §174). XC-04 done (main merged into research/paper, c7d9f5a57). XC-05 not needed: research/paper is no longer merged into main (owner 12-12: main gets the research ledger and rules/ only, through the lead, whose gates cover them). XC-26 done in substance: the owner answered all six questions on 2026-12-09, "Accept all recommended"; the doc-cut packet's status table and answer sheet now say so.
- 2026-12-12 ~14:15 EST (owner, in the PM session, relayed by the PM): "Sign off first (Recommended)". XC-19, XC-17 and
  XC-32 no longer come before XC-29, and XC-20 does not wait for them. They stay owed in the order Windows, Linux, macOS,
  each reviewed by research before the next starts. The paper says none has run. A later mismatch is a finding beside
  that result; the run of record is not re-graded, but a number shown to be wrong is corrected in the paper with a dated
  note. Kept until all three are reviewed (rulings §179): `trackA-commands.md`, `trackA-commands-redteam.md`,
  `rev13-*.md`, `v2/reproduction-*.md`, `v2/rp031-stage1-commands.md`, the frozen bin-root and its manifest, the freeze
  worktree and the rc1-exec and rc1-exec2 worktrees. This replaces XC-37's "after XC-29 the lead removes them".
- 2026-12-12 ~14:12 EST (research lead): XC-07 to XC-11 and XC-15's recompute are done; XC-10's results-repository item
  closed at MidiGenesis-out 2dcf0545b (local and remote equal).
- 2026-12-12 ~14:20 EST (research lead): reproduction hold list completed after reading every path in
  `trackA-commands.md` and its scripts. **Programs run:** `trackA-scripts/` (ta_files.py, ta_json.py, ta_paid.py) and the
  code of a fresh clone of 3190b5597, which git history keeps; the clone needs no file from the current tree. **Records read:**
  MidiGenesis-out (the rc1, rp031 and rc1-supp folders), `rounds/round6/results/` and `evidence-release/`,
  evidence-build.json, freeze-env.json, qt-listing.txt, bin-root-release-manifest.txt, and the gate log folder
  `.autonomy/evidence/MG-963/20261209T200610Z/`, which is not in git. **Documents the steps cite:** `rp031-protocol.md`,
  `rp031-report.md`, `rp031-report-v2.md`, `paid-supplement-draft.md`, `rc1-supplement-block-checks.md`, `rc1-supplement-spend-plan.md`,
  `rc1-disclosure-register.md`, `operator-contract.md`, `deviations.md`, `experiments.md`, `claim-table-rules.md`. In a
  fresh clone of MidiGenesis-out the E03-r2 and E06-r2 bundles must be joined from their parts first.
- 2026-12-12 ~14:25 EST (owner, in the PM session, relayed by the PM): "i authorize cleanup of all these after doing a rereun in wsl. do the wsl rerun them clean them up". Order is now XC-17 (Linux), then XC-19 (Windows), then XC-32 (macOS); deviation item 70, main c1101c723. XC-17 no longer waits for XC-19. Its per-entry part does not wait for XC-12; the round-level and paid parts do (rulings §185, §188). XC-12 part a verified 2026-12-12: count 6 of 6.
- 2026-12-12 ~15:32 EST (research lead): **XC-12, XC-13 and XC-28 done** (rulings §193, §198 to §200; packet sent at 15:22). XC-20 done except Slot K, which is being filled; Slot G filled, Slot L closed without counts (no
  session before the 400 USD study). XC-21 done (Slot I). XC-22 done (items 70 to 72 added). XC-24 done (candidate-studies.md section 1.1.1). XC-25 done (rulings §201). XC-27: all 164 file paths cited in the two papers resolve,
  by path on main or research/paper, at the commit named beside them, or in the results repository; the rights part is left for the final read. **Left before sign-off (XC-29):** the owner's three answers, Slot K, the final
  read, and the README closeout record. The reproduction (XC-17, XC-19, XC-32) comes after it.
- 2026-12-12 ~15:54 EST (research lead): **XC-20 and XC-27 done** (rulings §205, §208, §209). Left before XC-29: the owner's three answers and the final numbers of the README closeout record.

## State at sign-off (2026-12-12 17:06 EST, research lead)

This table replaces the state column above, which was last updated during the runs. "Done" names its source. "Gap" means accepted and disclosed, not done.

| Items | State | Source |
|---|---|---|
| XC-01, XC-02a-c, XC-03, XC-06 | done; the runs have ended. E15's fourth attempt overlapped other load and is not run. Custody rests on the compare at the end (46 of 46); the per-window lines were not read again for this table | rulings §19, §20, §174, §175, §177 |
| XC-04 | done: main merged in; both deviation files equal main's (73 items) | this branch, 2026-12-12 |
| XC-05 | **gap:** tests not run on this branch; the owner moved all tests to one final run | owner, ~14:30 EST |
| XC-07 to XC-11 | done | xc07-provenance.tsv; xc08-10-checks.md; xc11-deviation-review.tsv; §175, §177 |
| XC-12 | done for MG-820, 821 and 824, compared with the papers; **gap:** MG-823, 826 and 827 not run | §188, §193; xc25-review.md section 3 |
| XC-13 to XC-15 | done | §178, §194 to §202; xc15-holm-recompute.md |
| XC-16 | done | item 38 |
| XC-20 to XC-25 | done; Table 11 now runs to item 73 | §180, §201, §205, §208 |
| XC-26 | done: the owner accepted all recommendations on 2026-12-09 | packet, "Already decided" |
| XC-27 | done: final read (§209); cited file paths of the four papers checked again on the final text, each found on this branch, at its pinned commit, in Git history or in the private results repository; one is already marked "not found". **Gap:** web links not opened | §209; this check |
| XC-28 | done: the owner answered "1 A, 2 A, 3 A" on 2026-12-12 at 17:07 EST | §222 |
| XC-29 | done: signed by the owner on 2026-12-12 at about 17:22 EST, at f724a0afc; confirmed at about 17:30 EST for e8b8bbf49, with the three gaps of §225 | §226 to §228 |
| XC-17, XC-18 | Linux: A-L1 and A-L2 accepted, A-L3 owed. After the sign-off by the owner's choice | §179, §213, §221 |
| XC-19, XC-32 | Windows and macOS owed, after the sign-off | §179, §185 |
| XC-30, XC-31, XC-33 to XC-35 | after the sign-off | this checklist |
| XC-36 | done (item 42); the rerun on the new corpus is a later backlog item | item 42 |
| XC-37 | done for the disclosures; the worktrees stay until reproduction is reviewed | §179 |
| XC-38 | done | above |
