# X06: research's checklist for the RC1 closeout (draft, research, 2026-12-09)

States refreshed on 2026-12-09 at about 19:40 EST, on `research/paper` at a60297e8e. See "State of each item" below.

This list covers what research must deliver or verify after the RC1 exploratory runs end and before Round 8 can merge.
Round 8's first merge into main waits for X06 (owner, Q-R8-1, 2026-12-09 16:47 EST: "After X06 (Recommended)").

It is a plan. It changes no ledger, registration, deviation row, spec or MG/RP id. No run output was read to write it.
out/, the holdout, its backup and MidiGenesis-out were not opened or searched.

## Sources

| Short name | File |
|---|---|
| R8 | Round 8 master plan, section 2.1, gates X01-X06 (`origin/round8/refactor`, `docs/lab/engineering/rounds/round8/round8-master-plan.md`) |
| REV18 | [rev18-reconciliation.md](rev18-reconciliation.md), sections 13-14 (closeout blockers REV-11, REV-06, REV-14) |
| REV11 | [rev11-limitations-register.md](rev11-limitations-register.md) (42 entries, X1-X15, "To fill at closeout") |
| REV13 | [rev13-reproduction-plan.md](rev13-reproduction-plan.md) (Tracks A, B, C; section 1 rule edits; section 6) |
| MAP | [lab-consolidation-map.md](lab-consolidation-map.md), section 4 (owner decisions 1-7) |
| BRN | [../round7/baseline-readiness-note.md](../round7/baseline-readiness-note.md) (C1-C3, T017, release-folder manifest) |
| MAT | [../round7/run-readiness-matrix-2026-12-08.md](../round7/run-readiness-matrix-2026-12-08.md) (order item 6, window note) |
| CMD | [../paper/v2/rp031-stage1-commands.md](../paper/v2/rp031-stage1-commands.md) (paid-run rulings) |
| RPT | [../paper/v2/rp031-report.md](../paper/v2/rp031-report.md) (skeleton, steps 1-17, tables T1-T8) |
| RULES | [../paper/v2/reproduction-rules.md](../paper/v2/reproduction-rules.md) (units, tolerances, causes, labels, record pins) |
| PLAN | [rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md), section 2.8 (RC1 SLOT A-J) |

## How to read the items

- **Waits on** names the run, entry or decision that must exist first. "None" means it can start now.
- **Prep now** is "yes" when the item can be prepared before the runs end without reading any run output. "Partial"
  means a template or draft can be made now and the values are filled later.
- **Owner** is the party that does the work. Research verifies every item it does not own.
- The closeout record is the closeout section of `docs/lab/paper/README.md` (MAP and PLAN: it replaces the old ledger
  files). Until the documentation cut, it can sit in this folder and move later.
- Items XR-01 to XR-26 are in dependency order. An item never depends on a later one in that range. XR-27 to XR-32
  were added on 2026-12-09 evening and are appended to keep the numbering. They are in dependency order among
  themselves. XR-22 to XR-26 also wait on some of them, as stated in each new row.
- **State** is one of: done (with the commit), in progress (what exists, what is left), or open.

## State of each item (2026-12-09, about 19:40 EST)

Counts: 5 done, 12 in progress, 15 open (32 items).

| ID | State | Evidence (commit) | What is left |
|---|---|---|---|
| XR-01 | done | c0727899d: RPT section 2 pins filled. Protocol and supplement sha256 match the registered prefixes. RV, midigenesis_ws and midigenesis hashes from manifest cddd8b152. | Nothing. |
| XR-02 | done | Rulings in CMD with commits: R4 and R7 15883d90a, R6 1386e257b, R8 variance block c0727899d, R9 undefined realised key dd710290c (from REV-12), R10 truncated role answers fcb838c67. MG-923 `met` fields named in RPT step 9. All copied into RPT sections 5 and 8 (b73c8de7f). No TODO left in RPT. | No deviation row was needed: no ruling reads beyond the registered text. |
| XR-03 | open | Draft wording in REV13 section 1, edit 2. | No deviation-log row and no owner answer yet. Must land before any A1 output. |
| XR-04 | in progress | Decision packet 73b2cdc54 (7 decisions, recommendations, 25 registration paths in repath.cpp, answer sheet). | The "Owner answer" column is empty for all 7. Send through the PM; record the answers in MAP section 4. |
| XR-05 | done | a5ea7a526: `rev11-fill-sheets.md`, 44 sheets (42 entries, RP-031, supplement). Each names its evidence files, fill fields and shrink counts. All values blank. | Nothing until XR-17. The sheets sit beside REV11, not inside it. |
| XR-06 | in progress | PLAN 2.8 SLOT A-J exist. cd15d9e4d corrected SLOT G to items 32-35. The split map a20ebd4bc places the slots and the new Table 11. | The feed column (slot to XR item and file) is not written. |
| XR-07 | done | bc2552cc3 (REV-06 reframe). Checked by the REV-17 delta check 8b0f62aa0: 170 sentences, 159 correct, 11 fixes queued (see XR-29). | REV18 rows REV-06, 1.2-1 and 5.1-a/b can be marked done. |
| XR-08 | done | c094637f9 (record check) and 32c168faf (`v2/reproduction-C.md`: pass; MG-963 gate 200610Z log hashes; 66/66 r7_equiv; runner_slim first-attempt pass). | One gap: the ledger cites run 185826Z, not 200610Z. Carry it to XR-25. |
| XR-09 | open | None. | The custody summary table is not drafted. |
| XR-10 | in progress | RPT section 3 shell (paid lines). The paid-line table in `experiments-inventory-draft.md` has a C2 column (a20ebd4bc, 99621d858). | The offline per-entry C2 rows. All values wait on the run files. |
| XR-11 | open | RPT T1 and section 7 shells exist. | Waits on the last paid line and the window close. |
| XR-12 | in progress | `experiments-inventory-draft.md`: 42 RC1 rows and the paid-line table, outcomes blank (a20ebd4bc); X1-X8 sources settled in `experiments-discrepancies.md` (99621d858). RPT section 4 shell. | Every status and count waits on the operator log and verified result files. |
| XR-13 | open | None. | Waits on XR-12 and the MidiGenesis-out pushes. |
| XR-14 | in progress | RPT section 8 (b73c8de7f) lists D32-D35 with append commits and rulings R0-R10 with commits. Item 35 exists: 412db032c (19:01 EST), on local main only. Ruling times checked so far: R1 17:34:08 before the first A+B call at about 17:34:35; R2 18:03:01 (R3 2e1657a0d). | Byte check of rows 32-35 after XR-28. Commit times against the first affected call for every other ruling, from the operator log. |
| XR-15 | open | None. | Waits on all offline entries. |
| XR-16 | in progress | RPT skeleton extended at b73c8de7f: rulings with commits, empty T3b (key recount) and truncation column, limitations 11-12. | Every table is empty. Waits on XR-10 to XR-14. |
| XR-17 | in progress | The fill sheets (XR-05) are ready. | All 42 values wait on verified result files. |
| XR-18 | open | None. | Waits on XR-03, XR-13 and XR-15. |
| XR-19 | open | None. | Waits on a Linux build of 3190b5597 and XR-18. |
| XR-20 | open | None. | Waits on XR-18 and XR-19. |
| XR-21 | in progress | `paper/candidate-studies.md` draft 254e1ea0c (CS-1..CS-10, oracle prerequisites, rejected designs, 11 owner questions). Readiness tracker 33805182e (48 prerequisites). | RC1 cost per cell from XR-16 T7. |
| XR-22 | open | None. | Waits on the results and on XR-27, XR-29 and XR-30. |
| XR-23 | open | The delta check 8b0f62aa0 is a pre-step only. The lit sweep integration c7f5935b6 and the C05/C20 nodes 9a074da35 changed claim wording that the rerun must check. | Waits on XR-22. |
| XR-24 | in progress | Package manifest c758d0b28; README draft with locator tables 7af25ed9d; REV-15 fixture scan c2ad026f7. | Locator SHAs must be re-taken (XR-32). Path check waits on XR-22. |
| XR-25 | in progress | Inputs drafted: `findings-backlog.md` (c26ed7ecb; placements 51932a979, a8e1f4222, 7d09de9ae: MG-1043/1044, 1054, 1058, 1104-1108), `reviews.md` (2ad7f4e00, 20 open items). | The packet itself. Add the XR-08 ledger gap and any parked XR-04 decision. |
| XR-26 | open | None. | Waits on XR-25 and XR-27 to XR-32. |
| XR-27 | in progress | `rev16-split-map.md` a20ebd4bc (107 headings). `paper/technical-report.md` draft committed at a60297e8e (12 sections, 1,747 lines, 167 cross-reference changes), assembled from manuscript sha256 bc702df7.... `manuscript.md` is unchanged. | The split commit itself: cut `manuscript.md` to its new outline. |
| XR-28 | open | Item 35 is on local main (412db032c), not on research/paper. | Merge main between gates. |
| XR-29 | open | Queued: 11 REV-17 delta fixes (8b0f62aa0); C05/C20 list, 8 text edits and 4 reference entries (9a074da35). | Waits on XR-27 (and XR-28 for fixes 4-6). |
| XR-30 | in progress | Disclosure table rows 26-34 in the manuscript, checked in substance by 8b0f62aa0 (E11). Split map: new Table 11 in manuscript section 6.3. | Row 35 is missing (delta fix 6). Rows for any item after 35. |
| XR-31 | open | `mg1106-port-rules-goldens.md` 3c4062bd6 (19 items, 73 cases); `s6-golden-cases.md` (G01-G22); G21d computed case 06a54d5ad. | No second hand pass yet on either file. |
| XR-32 | open | README draft locator table uses SHAs at 51932a979. | Waits on the deletion commits. |

Tonight's work not tied to one item: the songwriter guide brought current with the frozen build (2eaf3e6a8 review,
344a6282a edits, 24 fixes) and the S-9/S-11 protocol clauses (1daa3f7c2). Both feed the 400 USD study, not X06.

## Phase 1: prepare now (no run output needed)

| ID | Deliverable or check | Waits on | Lands in | Acceptance | Owner | Prep now |
|---|---|---|---|---|---|---|
| XR-01 | Fill the pin TODOs of the RP-031 report: full sha256 of rp031-protocol.md (f84834c5...), paid-supplement-draft.md (cbab5b65...), RV mg_qt_tests (379ee276...), and the names and sha256 of the frozen midigenesis_ws and midigenesis binaries. | None. The values come from committed records (freeze record 3b30d4a9b, release-folder manifest cddd8b152, the registration rows). | RPT section 2 | Every TODO in section 2 replaced with a full value and its source commit. Each value equals the committed record. | Research | yes |
| XR-02 | Fix the open analysis rules of the RP-031 report before any adherence value exists. Done at 15883d90a (CMD "Pre-analysis rulings", 19:08 EST): arm B as registered (ruling R4), direction C greater, engine seeds 1-5, arm C cell = committed plan at the 5 seeds (route's final song as sensitivity only), hash re-check with `cmake -E sha256sum`. Later rulings: variance block c0727899d, undefined realised key dd710290c, truncated role answers fcb838c67; all copied into RPT sections 5 and 8 (b73c8de7f). | None. Must land before RPT step 9. | CMD (rulings). RPT sections 5 and 8. A dated row in `docs/lab/paper/v2/deviation-log.md` only if a rule reads beyond the registered text. | Every TODO in RPT section 5 points to a committed ruling. Each ruling's commit time is before the first adherence computation. Any deviation row has the owner's approval relayed by the PM. | Research (draft); owner via PM (any deviation row) | yes (two points left) |
| XR-03 | Track A label decision. Same-host recomputation on the frozen bytes is labelled "same host, frozen binaries, recomputation". It is never called an independent-host reproduction. The A3 rebuilt-binary leg is optional. The independent second host (A-ind) is listed as not done. | None to decide. Must be decided before any reproduction output (RULES, last paragraph). | One dated, owner-approved row in `docs/lab/paper/v2/deviation-log.md` (REV13 section 1, edit 2). Edit 1, the record pins, is already in RULES. | The row is committed before the first A1 output. It quotes the owner's words and time. If the owner declines, Track A is reported as "not run" and A1 does not start. | Owner via PM; research drafts | yes |
| XR-04 | Owner decisions for the documentation cut (MAP section 4), sent as one packet through the PM. See the sub-table below. | None to prepare. Decisions 1 and 2 take effect only after the runs and after X06. | MAP section 4 (decision record: owner's words verbatim, with time) | All seven decisions recorded, or each one parked with a stated default. No file moves or deletes before its decision. | Owner via PM; research drafts | yes |
| XR-05 | Fill procedure for the limitations register: for each entry, name the result.json field or count that fills "Actual outcome" and "Actual effective n", and each shrink count (zero pairs, k, refusals, undefined boundaries, distinct realisations, fuzzed cells). | None. Uses only the registry and the entry contracts. | REV11 "To fill at closeout" (a per-entry field map) | All 42 entries have a named source field for every empty column. No value is entered. | Research | yes |
| XR-06 | Slot map for the internal paper: SLOT A-J (PLAN 2.8) each tied to the item below that feeds it. | None | PLAN section 2.8 (a feed column), or the manuscript's slot comments | Every slot names its source item and file. SLOT I is marked "after C-H". | Research | yes |
| XR-07 | REV-06 reframe (closeout blocker): the manuscript as an internal exploratory report. Shorter title, abstract that leads with the problem, answered and deferred questions apart, negatives beside positives. Results stay as empty slots. | None. Slots are filled in XR-22. | `docs/lab/paper/manuscript.md` | Title and abstract no longer present a paper for review. Answered and deferred questions are in separate sections. Every RC1 number is still a slot. REV18 rows REV-06, 1.2-1 and 5.1-a/b can be marked done. | Research | yes |
| XR-08 | Track C1: recompute the sha256 of the equivalence report, the gate manifest (fc1c9791...) and its logs. Confirm every r7_equiv_* test and research.r7_runner_slim passed in gate MG-963/20261209T200610Z on 3190b5597. List deviation item 26's open D items. | None. Reads gate records only, not run outputs. The PM schedules it. | `docs/lab/paper/v2/reproduction-C.md` | Every hash equals the recorded value. The passed set equals the one the record names. Label: "equivalence of the simplified experiment code on development inputs, before the freeze". A hash that differs is a custody finding sent to the PM. | Research | yes |

### XR-04 sub-table: the seven documentation-cut decisions (MAP section 4)

| # | Decision | Earliest it can take effect |
|---|---|---|
| 1 | E17 transition variants (27 files) move unchanged to `tests/fixtures/`, `manifest.sha256` checked, docs copy deleted | After the RC1 runs (E17 reads the folder) |
| 2 | `round6/experiments-r6.md`: stays for good, or moves after X06 with a `repath.cpp` change | After X06 |
| 3 | Paper-side registered files: merge `v2/deviation-log.md` into `deviations.md`; fate of `v2/decision-rules.md`, `v2/rp031-protocol.md`, `v2/paid-supplement-draft.md` | After XR-15 and XR-14 cite them |
| 4 | The 11 research files count on their own, or become chapters of volumes 10 and 11 (39-file cap) | Round 8 documentation phase |
| 5 | Stale paths inside frozen records resolve by commit SHA through a locator table in `paper/README.md` | Before any file those records name is deleted |
| 6 | The 400 USD study protocol: its own frozen file, or a frozen section of `candidate-studies.md` | At that study's registration |
| 7 | `tests/evidence/entries/m9/real/help.json`: re-record in Round 8, or keep the old default as a dead string | Round 8 |

## Phase 2: during the window (until Sat 2026-12-12 23:59 EST)

| ID | Deliverable or check | Waits on | Lands in | Acceptance | Owner | Prep now |
|---|---|---|---|---|---|---|
| XR-09 | Before-window custody: before each run window, the operator compares `<bin-root>/release` with the 46-file manifest (cddd8b152, blob f3557d99...), recomputes the Qt listing (C3, before each paid window) and reruns freeze-env. Research checks that each window has its comparison line. Quiet windows for E46, E41 and E49; every other entry logs the active agent count. | Each run window | Operator log and run notes (MidiGenesis-out). Research's summary in the closeout record, custody section. | One comparison per window: 46 of 46 equal, 0 extra, 0 missing; Qt listing equal; freeze-env equal. Any difference makes the runs after it not_run / provenance_mismatch or environment_mismatch. Quiet-window entries show no Round 8 agent, gate or MIDI lane activity. | Engineering (operator); research verifies | partial (summary table now) |
| XR-10 | C2 provenance, line by line. Paid lines: requested and served model ids equal claude-opus-5-5; `--effort medium` and `--timeout 600` in result.json or the run record. Offline entries (FZ-06): every recorded call names the frozen release configuration and program; argv, order and count match the frozen plan listing. | Each paid line's result.json and wire log; each offline entry's run manifest | RPT section 3 (paid). The closeout record (offline, one row per entry). | Every line and every entry has a row with pass or provenance_mismatch. A mismatch marks that run not_run / provenance_mismatch and its cells failed under ITT. No row is left blank. | Research | partial (table shells now) |

## Phase 3: after the window closes

| ID | Deliverable or check | Waits on | Lands in | Acceptance | Owner | Prep now |
|---|---|---|---|---|---|---|
| XR-11 | Close the spend record: `RV spend-total` once after the last paid line. Sum the wire logs per arm and per share. | Last paid line; window close | RPT T1 and section 7. The closeout record (spend). | Wire-log totals equal the recorded totals exactly, as decimal strings. Research share at most 500; RP-031 inside its 40 USD; stage 2 inside `--cap 499.00`. No spend after the hard stop. | Research; PM confirms | no |
| XR-12 | Run inventory (R8 X01, closeout blocker REV-11): planned, attempted, valid, invalid, failed, refused, skipped, not_run and not_estimable, per entry and per paid cell. Includes the step 1 connect line (skipped, not retried, 0 sent), the P001 rc 2 usage refusal (not a failed brief), the P011 plan refusal (failed brief under ITT), E43 and E63 (not_run / holdout_sealed), the MG-776 verification (not run), E32 part 2 (not run). | XR-10, XR-11, the operator log, all entries ended | RPT section 4 (paid). The closeout record (all entries). Feeds SLOT A and SLOT C. | Every planned unit has exactly one status. Attempt counts equal the operator log. Every refusal names its reason code. No hidden retry. | Research; PM checks against the operator log | partial (status list now) |
| XR-13 | Custody at the end: the bin-root custody copy in MidiGenesis-out compared with manifest cddd8b152; every run folder's MANIFEST.sha256 and songs index.csv checked in the custody copy; the MidiGenesis-out commit that holds them recorded. The record, freeze-env.json and qt-listing.txt are in the custody copy (BRN, T017). | XR-12; all outputs pushed to MidiGenesis-out (R8 X02) | The closeout record, custody section (paths and sha256 only) | 46 of 46 equal. Every folder's files equal its manifest and index. The repository holds hashes and paths only, no prompt or answer text. Any mismatch stops the analysis and goes to the PM at once; the custody copy is the reference. | Research (verifies); engineering (pushes) | no |
| XR-14 | Deviation log review. Both logs append-only from cac9854ca. Rows 32-34 match the owner-approved texts byte for byte. RPT names items "32-35": confirm whether a row 35 exists and where. Each CMD ruling (step 1 line 1, arm C `--work`, P011 refusal) was committed before the calls it governs (commit times against the first affected call). RPT ruling R4 has its text and commit. E64's format-loss list was fixed before cell 1. Deviation item 26's open D items are carried beside their entries. | XR-12 (attempt times); all rows written | RPT section 8. REV11 column "Deviation items". The closeout record. | Every ruling is either a dated deviation row or a disclosed procedure note, with its commit. No row was edited. Each ruling's commit time is before its first affected call. Every open D item is cited beside its entry. | Research | partial (row list and commit times now) |
| XR-15 | Closeout pipeline (MAT order item 6): MG-820 claim table (Holm once per family, m = 17 with not-run members counted), MG-821 tables, MG-823 reproduce, MG-824 drift, MG-826 pack, MG-827 reconciliation. E39 after its primaries, E26 last. | All offline entries ended; XR-09 | Run outputs in MidiGenesis-out; their hashes in the closeout record | Each step has a run folder, a manifest and a pass or a recorded failure. Research recomputes the hashes. Holm members that did not run count in m. | Engineering (operator); research verifies | no |
| XR-16 | RP-031 and supplement report: RPT steps 1-17 and tables T1-T8. Arm D ranking, arm R and realisation at 5 engine seeds run offline on the frozen build first. Holm m = 3 reported as exploratory. ITT primary, per-protocol as sensitivity. Cost per cell for Round 7 (T7 / section 7). | XR-02, XR-10, XR-11, XR-12, XR-13, XR-14 | `docs/lab/paper/v2/rp031-report.md`. Feeds SLOT G. | Every table is filled or marked not run with the reason. No prompt or answer text. The "SKELETON" status line is replaced. The report's sha256 is recorded in the run notes. | Research | partial (skeleton exists) |
| XR-17 | Per-entry outcome fill of the limitations register (closeout blocker REV-11). For all 42 entries: outcome (support, null, contrary, not_estimable or not_run, with reason), actual effective n, each shrink count, MDE at the achieved n for contrasts, deviation items cited. Fill the "Actual" column of X1-X15. | XR-05, XR-10, XR-12, XR-14, XR-15 (verified result files and claim table) | REV11 master register and cross-cutting table. Feeds SLOT C, D, E, F and H. | 42 of 42 rows filled from verified result files only. E43 and E63: not_run / holdout_sealed. E31 primary: not_estimable. E32 part 2: not run. Each value cites its result file hash. No new limitation is added without a source. | Research | partial (XR-05) |
| XR-18 | Reproduction Track A1, same host, frozen bin-root bytes, recomputation from stored outputs. Re-derive per-entry statistics, Holm families, tables, the E39 curve and the E26 census with the frozen mg_evidence. Paid outputs recompute-only (REV13 section 6): cost totals exact, provenance set-equal, plans re-realised with equal note hashes and SMF bytes, item 34 admission decisions identical. Zero paid. | XR-03 approved, XR-13, XR-15, window closed | `docs/lab/paper/v2/reproduction-A.md` | Per entry: reproduced / reproduced within tolerance / failed (with one cause from the closed list) / not reproduced (with reason), under REV13 section 3, column A1. E43 and E63: "not run in the record; nothing to reproduce". spend-total unchanged and no new wire-log line before and after. | Engineering (runs); research (compares, writes) | partial (report shell now) |
| XR-19 | Reproduction Track B2, Linux, same commit 3190b5597, no patches: recompute every A1 number from the stored Windows outputs. B1 (dev fixtures) runs first and its result is reported before B2; B2 still runs. | A Linux build of 3190b5597 with no patch; XR-13; XR-18 numbers to compare | `docs/lab/paper/v2/reproduction-B.md` | Tolerances of RULES section 2 and 2a. Any needed patch makes Track B "not reproduced (platform patch needed)". Label "same commit, alternate OS and toolchain"; WSL is "not an independent host". Never pooled with the record or Track A. | Engineering (Linux session); research compares | partial (report shell now) |
| XR-20 | Custody after reproduction: hash every record folder again after each track. Confirm zero paid (spend-total unchanged, no new wire-log line, no key in the environment). | XR-18, XR-19 | The closeout record, custody section | Every folder equals its manifest, as in XR-13. Any change is a custody failure reported to the PM at once. | Research | no |
| XR-21 | REV-14 candidate-study register (closeout blocker): add the RC1 cost per cell distributions (XR-16 T7), the candidate gap and recipe list, rejected options, future priorities and eligible listening material (R8 X05). RC1 curated loops and songs kept apart from all-attempt evidence. | XR-16, XR-17 | [rev14-candidate-studies.md](rev14-candidate-studies.md) (later `paper/candidate-studies.md`) | Every candidate has a cost-per-unit figure from measured RC1 cost or is marked "no RC1 measure". No RC1 outcome is pooled as confirmatory. Protocols are not required for closeout. | Research | partial (draft register 7feede747) |
| XR-22 | Paper results slots: fill SLOT A-H and J in the reframed manuscript (XR-07), then SLOT I. Reproducibility text uses only the per-track labels of XR-08, XR-18 and XR-19. | XR-07, XR-12, XR-16, XR-17, XR-18, XR-19, XR-08 | `docs/lab/paper/manuscript.md`, Section 6 and the slot sentences in front matter and method | No slot left. Every number traces to a result file hash or a closeout-record row. Denominators and null or negative findings stated (R8 X03). No "reproduced" without a track label. | Research | no |
| XR-23 | REV-17 rerun after the rewrite: rerun the final-audit checks on the filled manuscript. Covers the last open REV-17 point (Okuda and Jo Zenodo id), regenerating the older audit counts (REV18 2.1-e), and confirming that the C08 and C17 fixes of [rev17-leftovers.md](rev17-leftovers.md) and the SCoRe, Tan and Angermeir fixes of rev17-remaining-checks.md (6ebfbb92d) survived the rewrite. | XR-22 | [rev17-findings.csv](rev17-findings.csv) and [rev17-edits.json](rev17-edits.json) (dated rerun rows) | Every finding has a disposition (fixed, deferred with an owner, or rejected with a reason). No open blocker or major finding. | Research | no |
| XR-24 | Artifact and rights check (R8 X04, research part): every historical reference in the paper resolves (by path or by commit SHA through the decision 5 locator); REV-15 rules hold (no source PDF or extract shared, no prompt or answer text committed, paid outputs private). | XR-22, XR-04 decision 5 | The closeout record (artifact section) | Every cited path resolves at a named commit. No rule of [rev15-artifact-manifest.md](rev15-artifact-manifest.md) is broken. | Research; PM checks | partial |
| XR-25 | Owner disposition packet (R8 X06): unresolved attempts, costs and eligibility; holdout skips (E43, E63, MG-776 verification); the narrowed literature-audit scope (REV18 item 5); any XR-04 decision still parked; the XR-03 result if Track A was declined. | XR-12 to XR-24 | The closeout record (owner dispositions, owner's words verbatim with time) | Each open item has an owner disposition, relayed by the PM with the time. | Owner via PM; research drafts | partial (list now) |
| XR-26 | Research's independent closeout verdict and X06 sign-off. Research states, with pins, that REV-11, REV-06 and REV-14 are done and that XR-01 to XR-25 and XR-27 to XR-32 are met or disposed. The PM gives its own independent closeout. The owner signs X06. | XR-25 | The closeout record (research verdict, PM verdict, owner sign-off) | Research and PM verdicts are separate texts on named commits. The owner's sign-off is quoted with its time. Only then may Round 8 merge (Q-R8-1). | Research, PM, owner | no |

## Phase 4: items added on 2026-12-09 evening

| ID | Deliverable or check | Waits on | Lands in | Acceptance | Owner | Prep now |
|---|---|---|---|---|---|---|
| XR-27 | REV-16 split: cut `manuscript.md` to its new outline, with `paper/technical-report.md` (draft a60297e8e) as its companion. | None. Must land before XR-29. | `docs/lab/paper/technical-report.md`, `docs/lab/paper/manuscript.md`; split map `rev16-split-map.md` | Every one of the 107 headings is placed as the map says. The drift-test constraints of the map hold. The manuscript sha256 named in the technical report header is the pre-split one. | Research | yes |
| XR-28 | Merge main into `research/paper` for deviation items 32-35 and any item after 35. Re-read `deviations.md` and `v2/deviation-log.md` on the branch. | Main between gates (no merge while a gate runs) | `research/paper` (merge commit) | Items 32-35 present on the branch and byte-equal to main. Any item after 35 is listed for XR-14, XR-29 and XR-30. | Research | yes |
| XR-29 | Apply the queued manuscript edits after the split: the 11 REV-17 delta fixes (`rev17-delta-check.md`, 8b0f62aa0) and the C05/C20 list (`c05-c20-manuscript-edits.md`, 9a074da35: 8 text edits, 4 reference entries). Find each place by its anchor phrase, not its line number. | XR-27; XR-28 for delta fixes 4-6 (item 35) | `manuscript.md` and `technical-report.md`, in one change | Every queued edit applied or marked not needed with a reason. Wording matches `argument-nodes/C05.md` and `C20.md`. Counted totals unchanged (392 links, 317 works). | Research | partial (lists ready) |
| XR-30 | RC1 disclosure register: the disclosure table (new manuscript Table 11, section 6.3) lists every deviation item from 26 on, with item number and append commit. Add row 35 and every item after 35. | XR-28, XR-29 | `manuscript.md` Table 11; summary in manuscript section 4.5 (plan section 7) | One row per item 26 to the last item on main. Each row matches its item in substance. No row cites an unnumbered log row. | Research | partial (rows 26-34 exist) |
| XR-31 | Second hand pass on the golden cases: at least 5 cases of `s6-golden-cases.md` (S-6, R01 of the readiness tracker) and a sample of `mg1106-port-rules-goldens.md` (its R7). Confirm G22's E against G01's R_scope. Pin each file by sha256 at hand-off. | None | The two golden-case files (a dated second-pass note in each) | Every sampled value agrees, or the case is corrected with a mutation-log row. Each file is pinned by sha256 before engineering's implement step. | Research | yes |
| XR-32 | Re-take the locator SHAs of the README history table at each deletion commit: the SHA is the parent of the deletion commit. Check every row before the first named file is deleted. | XR-04 decision 5; each deletion commit | `docs/lab/paper/README.md` locator table (draft in `paper-readme-draft.md`) | Every row resolves with `git show <sha>:<path>`. No row still points at 51932a979 unless that is the true parent. | Research | no |

## What can be prepared now

- Fully now: XR-01 (report pins), XR-02 (two analysis rules left, before step 9), XR-03 (Track A label, before any
  reproduction output), XR-04 (doc-cut decision packet), XR-05 (register fill map), XR-06 (slot map), XR-07 (REV-06
  reframe) and XR-08 (Track C1, gate records only, when the PM schedules it).
- Templates now, values later: XR-09 and XR-10 (custody and C2 table shells), XR-12 (status list), XR-14 (row list
  and commit times), XR-16 (skeleton exists), XR-17 (via XR-05), XR-18 and XR-19 (report shells), XR-21 (draft
  register exists), XR-24 (path list) and XR-25 (packet list).
- Only after outputs: XR-11, XR-13, XR-15, XR-20, XR-22, XR-23 and XR-26.
- Added items: XR-27, XR-28 and XR-31 now; XR-29 and XR-30 after the split and the main merge; XR-32 only at the
  deletion commits.
- Done on 2026-12-09: XR-01, XR-02, XR-05, XR-07 and XR-08. XR-03 is still open and must land before any Track A
  output.

## Rules for every item

- Values come only from verified result files, wire logs, manifests and the operator log. Nothing is predicted.
- The run of record is never overwritten or re-graded. Reproduction failures are findings beside the entry.
- No search under out/, and nothing in out/r6-holdout or its backup is ever opened.
- No new MG or RP id from this list. Owner approvals are relayed by the PM, verbatim, with the time.
