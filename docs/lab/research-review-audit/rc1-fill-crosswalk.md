# RC1 fill cross-walk: fill sheets to report slots (written before any result exists)

Status: research, 2026-12-09, research/paper worktree. Read only: `rev11-fill-sheets.md` (FS),
`rc1-disclosure-register.md` (REG-D), `docs/lab/paper/v2/rp031-report.md` (RPT), `docs/lab/paper/manuscript.md` (MS),
`docs/lab/paper/technical-report.md` (TR) section 7, and the outcome rules of `docs/lab/paper/v2/decision-rules.md`
(DR, section 2, for the grade inputs only). No run folder, result file, wire log, holdout path or private run
repository was opened, listed or searched. No outcome is stated or predicted. Nothing else was edited.

Purpose: when the RC1 runs of record end, filling the write-up is a lookup. For each sheet this file lists the slots it
fills, the source record of each value (file pattern and field, never a value) and the verb rule its label allows.

RC1 is exploratory (owner, 2026-12-09). Every slot below is exploratory, whatever its label.

## 1. Slot inventory

Note on numbering: the brief named "the section 5 Results slots". In the manuscript, section 5 holds the X1-X8 offline
audit and no RC1 slot. The RC1 slots are A (abstract), B (section 4.2), C-H (section 6.2), Table 11 (section 6.3),
I (section 7.2) and J (section 8.2, item 18).

| Id | Where | What the slot asks for |
|---|---|---|
| MS-A | MS Abstract, last paragraph | One sentence: attempted, completed, valid, failed and not-run counts |
| MS-B | MS 4.2 Build and environment | Candidate SHA, toolchain, run window, operator environment per run |
| MS-C | MS 6.2 | Planned, attempted, completed, valid, failed, skipped and not-run counts per entry and arm; unique MIDI files; duplicates; seeds; models and versions; cost |
| MS-D | MS 6.2 | Check, census and by_construction entries |
| MS-E | MS 6.2 | The 17 registered contrasts: estimate, interval, raw and Holm-adjusted p, registered outcome category |
| MS-F | MS 6.2 | Re-analyses of recorded X8 units: E56, E57, E58 |
| MS-G | MS 6.2 | Paid supplement and RP-031: arms A+B, D, C; cost per arm; failures |
| MS-H | MS 6.2 | Every entry or part not run or not estimable, with its reason |
| MS-T11 | MS 6.3 Table 11 | Deviation items 26-35, each beside its entry or slot |
| MS-I | MS 7.2 | One sentence per pipeline step (plan, structure, tools, revision, metrics, re-execution) |
| MS-J | MS 8.2 item 18 | Limitations that appear only in the RC1 run outputs |
| TR-7 | TR 7 lead | RC1 entry detail (heading slot) |
| TR-7.1 | TR 7.1 | Per-entry detail from the run inventory |
| TR-7.2 | TR 7.2 | Historical grades under DR (not in the main text) |
| RPT-3 | RPT section 3 | Provenance and C2 row per paid command line |
| RPT-4 | RPT section 4 | Attempt ledger, every attempt, plus a totals row |
| RPT-T1 | RPT 6 T1 | Cost per arm (charged USD, tokens, calls, repairs, wall time) |
| RPT-T2 | RPT 6 T2 | Validity per arm (parses, compiles, realises, failed, uncertain, not started, failure codes) |
| RPT-T3 | RPT 6 T3 | Adherence per arm, ITT and PP, plus the route-final-song sensitivity row |
| RPT-T3b | RPT 6 T3b | Undefined realised key sensitivity per arm |
| RPT-T4 | RPT 6 T4 | C vs A, B, D: n pairs, zero differences, HL, interval, W, raw p, Holm p, MDE; ITT and PP |
| RPT-T5 | RPT 6 T5 | C2 block |
| RPT-T6 | RPT 6 T6 | Variance block (arm A, 4 samples) |
| RPT-T7 | RPT 6 T7 | Per-brief table with truncation counts |
| RPT-T8 | RPT 6 T8 | Qwen stratum (declared not part of this release) |
| RPT-7 | RPT section 7 | Cost per cell for Round 7 |

Count: 26 slot units (11 in MS counting Table 11 as one, 3 in TR, 12 in RPT).

## 2. Keys

### 2.1 Source records (patterns and fields only)

Offline entries (FS 1.2). `E-NN` is the entry number; `<run-id>` the run folder.

| Key | Pattern | Fields used |
|---|---|---|
| RJ | `out/experiments/E-NN/<run-id>/result.json` | `result.outcome` (or `not_run: <code>`, `not_estimable: <reason>`); primary estimate; interval; raw p (contrasts); effective and registered n |
| AJ | `out/experiments/E-NN/<run-id>/attempts.jsonl` | technical exclusions, timeout-guard cuts (count and list) |
| MF | `out/experiments/E-NN/<run-id>/MANIFEST.sha256` | per-file sha256 (check 1.3 item 1) |
| DV | `out/experiments/E-NN/<run-id>/deviations.md` | entry-level deviation ids (the "+ new" field) |
| IX | songs `index.csv` in the run folder | sha256 per .mid; file count; duplicates |
| JR | run journal and redacted stdout/stderr in the run folder | argv, call order (FZ-06 check) |
| OL | operator log line and run notes (MidiGenesis-out) | agent count, quiet-window note, window times |
| CU | MidiGenesis-out custody copy | commit id only; before-window bin-root line (46 of 46 vs manifest cddd8b152) |
| RL | PM run list for the window | entries not run (E43, E63) |
| FT | R6-242 family table (DR section 2) | Holm-adjusted p and predicate over m = 17 |
| FR | freeze record and `bin-root-release-manifest.txt` | candidate SHA, toolchain, bin-root identity |

Paid lines (FS section 4, RPT sections 3-5). Paths are relative to the MidiGenesis-out root.

| Key | Pattern | Fields used |
|---|---|---|
| PJ | `runs/<run-id>/<line>/result.json` (stage 1 `runs/rp031/<utc>/`, lines `O/...`; stage 2 lines `O2/...`) | rc; `replayed`, `refused`; `real.uncertain`; requested and served model ids; effort; timeout; role results (`ok`, `stop_reason`) |
| PW | redacted wire log per line | requests dispatched; served ids; tokens; charged cost; first-dispatch and last-result times |
| PC | checkpoint file per line | replay state |
| PI | `index.csv` per run (brief, arm, candidate, seed, model id, cost) | cell list; sha256 per file |
| PP | arm D `pool.json` and rank output | selected plan per brief |
| PA | `studio lab attributes --mode e63 --json` output per realised song | `share`, `attributes[].met`, `realised.key` confidence |
| PS | `studio stats paired` and `studio stats adjust` output | method id, n pairs, zero differences, HL, interval, W, raw p, Holm p, achieved MDE |
| PL | spend ledger (`RV spend-total`) and operator log | share spent before and after; attempt classes and times |

### 2.2 Labels and verb rules (MS section 1, evidence-label table)

| Code | Label | Verbs allowed | Never used |
|---|---|---|---|
| O | Observed | ran, produced, refused, matched, failed | "shows that the design works" |
| PT | Product test | passes, enforces, rejects by construction | "evidence of benefit" |
| EA | Exploratory association | was associated with, differed by, was higher in this sample | confirms, proves, causes, improves; "significant" without "exploratory, unadjusted" or "Holm-adjusted, exploratory" |
| G | EA or O under a pre-run interpretation guard (E10, E15, E59) | as for the base label, but no direction reading unless the guard check is computed and agrees | any direction verb when the guard check is absent or disagrees |
| NR | Not run or not estimable (MS-H) | "was not run (reason code)", "was not estimable (reason)", "keeps p = 1 in Holm" | "null", "no effect", "not distinguished" (DR O-5, O-6) |

A null under EA is written "not distinguished at the stated MDE" (FS 1.5; RPT section 1). Registered outcome names
(`support`, `null`, `contrary`) are quoted as registered category names only (MS section 9, item 18).

## 3. Cross-walk (44 sheets)

Every offline sheet also fills MS-A and MS-C (status and n, from RJ, AJ, IX, OL) and TR-7.1 (the full template
sentence and the disclosure sentence). Any sheet with a status other than "ran", or a part not run, also fills MS-H.
Any sheet whose "+ new" deviation field is filled also fills MS-J. These four are not repeated in the rows. "Extra
sources" are added to RJ, AJ, MF, DV, JR, OL and CU, which every offline sheet uses.

### 3.1 Offline entries

| Sheet | Kind | Main slot | Other slots | Extra sources (pattern: field) | Label |
|---|---|---|---|---|---|
| E01 (MG-772) | check | MS-D | - | per-call config list (arms release, core-release, fp-fast-probe); evidence-build.json configuration record; per-engine mismatch list | O |
| E02 (MG-783) | contrast C02-R1 | MS-E | TR-7.2 (FT); MS-T11 none | ablation manifest: sha256 of ablated plans and segmentation script; manipulation-check counts; excluded-plan list | EA |
| E03 (MG-784) | contrast C16-R1 | MS-E | TR-7.2 (FT) | per-parameter grid record; per-song rho table; dead-zone count | EA |
| E04 (MG-770) | contrast C15-R2 | MS-E | TR-7.2 (FT); MS-T11 rows 26, 28 | R6-018 plant manifest; shipped threshold in run config; refusal list; negatives per source | EA |
| E05 (MG-771) | contrast C05-R2 | MS-E | TR-7.2 (FT) | item manifest: seeded edit class per item | EA |
| E06 (MG-775) | contrast C07-R3 | MS-E | TR-7.2 (FT) | `cases.json` expected decisions; lock table per proposal; principal per pair; runner wall time (OL) | EA |
| E07 (MG-774) | check | MS-D | MS-T11 row 26 | per-item export and re-import records; smf.py side output; evidence-build record of the R6-224 fix | O |
| E08 (MG-773) | contrast C09-R1 | MS-E | TR-7.2 (FT) | kill schedule; process exit records; hash check of accepted revisions | O (count, no test; see flag 4.3) |
| E09 (MG-780) | check | MS-D | - | seed list in the manifest; per-metric seed SD table | O (estimate with interval, no comparison) |
| E10 (MG-781) | contrast C13-R3 | MS-E | TR-7.2 (FT) | guard flag per campaign; evaluation count per arm; KEY sensitivity recount (guard) | G over EA |
| E11 (MG-782) | census | MS-D | - | pool hash per ranker | O; PT for the by-construction discordant count (V2:50) |
| E13 (MG-778) | census | MS-D | - | R6-220 loader census output; regenerated-corpus MANIFEST | O |
| E14 (MG-777) | check | MS-D | - | decorator config per cell; 10-repeat determinism log | PT (scripted mock) |
| E15 (MG-779) | check | MS-D | MS-T11 row 26 | canary manifest; poller log; FZ-08 recheck record; out-of-process canary count (guard) | G over O |
| E17 (MG-785) | contrast C17-R3 | MS-E | TR-7.2 (FT); MS-T11 row 26 | engine id per realisation; governance call check; defined-boundary counts per arm; MG-766-off check record | EA |
| E26 (MG-825) | check | MS-D | TR-7.2 (DR input: file-level identity per entry) | arm B fresh-worktree commit and configure log; bundle file list | O |
| E29 (MG-787) | contrast C06-R1 | MS-E | TR-7.2 (FT) | anytime trace per arm; repair-call log; 10% rerun census; tie count from `mg_evidence` | EA; NR wording if fewer than 5 non-zero pairs |
| E31 (MG-788) | contrast C18-R2 | MS-E (p = 1 place) and MS-H | TR-7.2 (FT); MS-T11 row 30 | bible and relation-plan files per album; coverage table; RJ `not_estimable` reason | NR; O for secondaries |
| E32 (MG-792) | contrast C18-R4 | MS-E (part 1) and MS-H (part 2) | TR-7.2 (FT); MS-T11 rows 26, 27, 29, 30 | fold threshold record; planted pair manifest; C59b fixture hash | EA (part 1); NR (part 2) |
| E34 (MG-793) | by_construction | MS-D | - | mock script log; test-seam flag for the screen-off ablation | PT |
| E35 (MG-794) | by_construction | MS-D | - | path per input; cell list with `not_applicable` and `incomplete` cells | PT |
| E36 (MG-797) | by_construction | MS-D | - | role-subset census; script per case; enforcement logs | PT |
| E39 (MG-822) | census | MS-D | TR-7.2 (DR input: M-2 robustness label) | R6-123 family table hash; raw tables from source runs; not_run source list | O |
| E41 (MG-798) | check | MS-D | - | relation table hash (R6-138); per-call TIMEOUT exclusions (3600 s; AJ); quiet-window note (OL) | O |
| E42 (MG-799) | check | MS-D | - | paraphrase manifest hash; class per paraphrase; step list (`--step set` only) | O |
| E43 (MG-800) | contrast C13-R1 | MS-E (p = 1 place) and MS-H | TR-7.2 (FT) | RL only; no run folder expected | NR |
| E44 (MG-801) | census | MS-D | MS-T11 row 26 | engine family per realisation; distinct and duplicate realisation counts; fallback cells | EA (summary of a correlation matrix, with interval) |
| E46 (MG-802) | census | MS-D | - | process snapshots at start and end; logical processor count | EA (slope of wall time on note count) |
| E47 (MG-803) | contrast C04-R3 | MS-E | TR-7.2 (FT); MS-T11 row 31 | pair manifest (fault and locator); threshold per arm; random-locator permutations | EA |
| E48 (MG-804) | check | MS-D | - | R6-211 statement set hash; rebuilt MG-642 manifest (stage 2) | O |
| E49 (MG-805) | check | MS-D | MS-T11 row 26 | arm per case; per-call TIMEOUT exclusions (3600 s; AJ); seed list (SEED0 20261203) | O |
| E50 (MG-806) | contrast C05-R3 | MS-E | TR-7.2 (FT); MS-T11 row 26 | item record per arm; reachable code list | EA; NR if fewer than 25 codes |
| E51 (MG-808) | check | MS-D | MS-T11 row 26 | input hash per checker (product, reference, Python oracle); exposed-location list | O |
| E52 (MG-809) | contrast C01-R4 | MS-E | TR-7.2 (FT) | estimator mode per run (`studio theory key` argv); passage manifest; undefined-read list | EA |
| E56 (MG-811) | reanalysis | MS-F | MS-T11 row 26 | cells.jsonl seed check; `mgl_sha256` per plan; regenerated-corpus MANIFEST; tool-call share (RC1-3, optional) | EA (paired difference) |
| E57 (MG-812) | reanalysis | MS-F | MS-T11 row 26 | hint field per arm record; cells.jsonl seed check | EA (two arms, discordant counts) |
| E58 (MG-813) | reanalysis | MS-F | MS-T11 row 26 | recompile record per plan; frozen cause list (a)-(d) | O |
| E59 (MG-815) | contrast C13-R1 | MS-E | TR-7.2 (FT) | control generator seed; SMF import path record; metrics unknown after import; common-weight-set recount (guard) | G over EA |
| E60 (MG-816) | by_construction | MS-D | - | `cases.json` class per case; class-order seed | PT |
| E63 (MG-817) | contrast C01-R3 | MS-E (p = 1 place) and MS-H | TR-7.2 (FT) | RL only; no run folder expected | NR |
| E64 (MG-818) | check | MS-D | - | perturbation and strength per item; named format-loss metric list | O |
| E65 (MG-819) | check | MS-D | - | preset read back from each realisation record | O |

Totals by main slot: MS-D 22 (13 checks, 5 censuses, 4 by_construction); MS-E 17 contrasts; MS-F 3 reanalyses. 22 + 17
+ 3 = 42. Declared for MS-H before the runs: E43, E63, E32 part 2; E31's primary is declared not estimable (FS) and is
to be confirmed from RJ.

### 3.2 Paid sheets

| Sheet | Main slot | Other slots | Sources (pattern: field) | Label |
|---|---|---|---|---|
| RP-031 stage 1 | MS-G | MS-A, MS-C, MS-J, MS-T11 rows 32-35, TR-7.1, RPT-3, RPT-4, RPT-T1, RPT-T2 (failed, uncertain, refused only), RPT-T3 (A, B, C, R), RPT-7 | PJ, PW, PC, PI, PL; adherence from PA | O for counts and cost; EA for any arm-to-arm statement; no p by protocol |
| Paid supplement (stage 2) | MS-G | MS-A, MS-C, MS-J, MS-T11 rows 32-35, TR-7.1, RPT-3, RPT-4, RPT-T1 (arm D USD per brief vs C), RPT-T2 (failed, uncertain, refused, not started), RPT-T3 (A-D, R; ITT and PP), RPT-T4 (HL, interval, raw p, Holm decisions; ITT), RPT-7 | PJ, PW, PC, PI, PP, PA, PS, PL | EA, Holm m = 3; "Holm-adjusted, exploratory" |

## 4. Flags

### 4.1 Slots that no sheet fills

No sheet has a field for these. Each needs its own source at fill time.

| Slot | Gap | Source to use |
|---|---|---|
| MS-B | No sheet records candidate SHA, toolchain, run window or operator environment per run. | FR; OL; CU before-window line |
| MS-I | Synthesis slot; no sheet maps to a pipeline step. | Slots C-H once filled (suggested grouping in 4.5) |
| TR-7.2 | No sheet has a grade or registered-outcome field. FS 1.2 names RJ `result.outcome` as a source but no "Fill" line asks for it. DR also needs FT, E39's M-2 label and E26's identity. | RJ `result.outcome`; FT; E39 and E26 results; DR rules O-1..O-6 |
| RPT-3 | Sheets run the C2 check (FS 1.3 item 3) but have no per-line fields. | PJ, PW, PC, PI hashes; CU commit |
| RPT-T3b | No sheet field for the undefined-key recount. | PA `realised.key` confidence; ruling dd710290c |
| RPT-T5 | No sheet field for the C2 block. | PI lines `O2/c2-P001`..`P030`; PA |
| RPT-T6 | No sheet field for the variance block. | PI line `O2/var-a`; PA |
| RPT-T7 | No sheet field for per-brief values or truncation counts. | PA per cell; PJ role results (ruling fcb838c67) |
| RPT-T8 | Declared not part of this release; no sheet. | none (stays empty; ruling 50ee0f937) |

Slots that sheets fill only in part:

| Slot | Missing from the sheets |
|---|---|
| MS-A, MS-C | Sheet statuses are ran / not run / not estimable / excluded by timeout guard (FS 1.1). The slots ask for planned, attempted, completed, valid, failed and skipped. No sheet defines "valid", "attempted" or "skipped"; unique MIDI files and duplicates appear only in E44 and IX. A status mapping is needed before filling. |
| MS-E | No sheet has a Holm-adjusted p field (source FT) or a registered-outcome-category field (source RJ). No sheet step runs the m = 17 adjustment. MDE has a sheet field but no place in MS-E's slot text. |
| MS-T11 | Sheets cite deviation items 22 (E56-E58), 23 (E02, E04, E07, E13, E29, E44, E48, E56-E59) and 25 (E13, E56-E58), but Table 11 lists only 26-35. MS 4.5 promises rows for 26-35 only, so 22, 23 and 25 have no row beside their RC1 entries. Table 11 also has no row for the "+ new" deviations each sheet may add. |
| MS-J | Fed only by the "+ new" deviation fields and status reasons; no sheet field for "limitations seen only in the outputs". |
| RPT-4 | Sheets count failed, uncertain, refused and not-started cells; the ledger needs one row per attempt with time, rc, sent and charged USD (PL, PW). |
| RPT-T1 | Sheets give cost per cell (RP-031) and arm D USD per brief (supplement); tokens, calls, repairs and wall time have no sheet field (PW). |
| RPT-T2 | Parses, compiles, realises and failure codes have no sheet field (step 8 outputs). |
| RPT-T3 | The route-final-song sensitivity row has no sheet field. |
| RPT-T4 | n pairs, zero differences, W, achieved MDE and the PP sensitivity rows have no sheet field (PS). |

### 4.2 Sheets that fill no slot

None. Every one of the 44 sheets fills MS-C and TR-7.1 at least.

Sheet fields with no slot:
- Paid supplement: "arm B share of cells with at least one tool call". No RPT table has a column for it; it reaches
  MS-G only through the template sentence.
- E10, E15, E59: the interpretation guards (accepted 2026-12-09) have no "Fill" field for "guard check computed: yes/no;
  agrees: yes/no". Without one, the guard result has no recorded place, and MS-D or MS-E cannot show it.
- E56: the optional tool-call share (RC1-3) has no slot beside MS-F's "Description only".

Count note: the brief says 42 disclosure sheets. FS has 44 sheets: 42 offline sheets with a disclosure field, and the
RP-031 and paid-supplement sheets, which have none (REG-D section 6).

### 4.3 Slots that need the exploratory verb rules

These slots carry estimates, intervals, p values or arm-to-arm statements. They use the EA verbs, and any "significant"
needs "exploratory, unadjusted" or "Holm-adjusted, exploratory".

| Slot | Entries or rows | Note |
|---|---|---|
| MS-E | E02, E03, E04, E05, E06, E10, E17, E29, E32 (part 1), E47, E50, E52, E59 | Templates say "raw p {p}" with no label words; add "exploratory, unadjusted" beside each raw p and "Holm-adjusted, exploratory" beside each FT value. |
| MS-E | E10, E59 | Guard rule too: no direction verb unless the guard check agrees. |
| MS-D | E44, E46 | Correlation summary and slope: EA, though the slot says "Labelled product test or observed". The slot label line needs EA added for these two. |
| MS-D | E15 | Guard rule on an O label: "no connection made" only with the canary check. |
| MS-F | E56, E57 | A paired difference and two-arm discordant counts are comparisons; the slot says "Description only". Use EA verbs with no test. |
| MS-G and RPT-T4 | paid supplement C vs A, B, D | Registered Holm m = 3, reported as exploratory. |
| MS-G, RPT-T3, RPT-T5 | RP-031 and supplement arm-to-arm medians; C2 - C | Descriptive, but any sentence comparing arms is EA. |
| TR-7.1 | the rows above | Same rules as their main slot. |
| TR-7.2 | the 17 contrasts | DR category names (`support`, `null`, `contrary`) are quoted as registered names; MS section 9 item 18 forbids "supports" as a claim. |
| MS-I, MS-J | any sentence built on an EA row | Inherit EA. |

Label mismatches to settle before filling:
- MS-E says every contrast is "Labelled exploratory association". E08 reports a loss count with no test, and E31, E43
  and E63 report a status. These are O or NR, not EA.
- MS 6.1 says "Registered grades are kept as a record outside the main text", but MS-E asks for "the registered
  outcome category as a historical fact" in the main text. One of the two must change.
- The label table has no label for "not run" or "not estimable". NR in 2.2 is a proposal; it follows DR O-5 and O-6.

### 4.4 Wording that states or presupposes an outcome

Quoted as written. Each should become neutral before the fill, or be confirmed from the named record first.

Manuscript:
1. MS Abstract: "the paid supplement's role route (arm C) against one-shot plans at a matched median cost (arm D)".
   Whether arm D matched arm C's median cost is a sheet field (supplement: "arm D median USD per brief vs C"). Neutral:
   "designed to match arm C's median cost".
2. MS section 1: "The one registered matched-budget contrast of roles against one-shot plans". Same point. Neutral:
   "registered as a matched-budget contrast".
3. MS section 9, item 5: "Apart from the paid supplement's exploratory arm C against arm D (Section 6), those
   comparisons did not run at matched budget." This presupposes C vs D ran, at matched budget. Neutral: "Apart from the
   paid supplement's arm C against arm D, registered at a matched budget (Section 6)".
4. MS-H: "Already declared before the runs: E43 and E63 are not run (holdout sealed); E32 part 2 is not run
   (item 29)." FS says to confirm each from RL or RJ. Neutral: "declared before the runs not to run ...; the status is
   confirmed from the run list".
5. MS-T11 row 29: "its secondaries are not estimable, not exclusions". Neutral: "its secondaries are declared not
   estimable".

RP-031 report:
6. RPT section 9, item 3: "Arm B reached its tool-loop limit in 6 of 6 stage 1 cells". This is a run outcome, already
   in the command file. If kept, label it Observed with its source; otherwise move it to MS-G at fill time.
7. RPT section 8, row R4: "its stage 1 failures stand as model outcomes under ITT". Presupposes stage 1 arm B failures.
   Neutral: "any stage 1 failures stand as model outcomes under ITT".
8. RPT section 9, item 6: "The Claude arms may be favoured." All arms are Claude arms; the sentence names a direction.
   Neutral: "Tuning on these prompts may bias adherence in either direction against untuned prompts."
9. RPT T1, row R: the "charged USD median" cell is pre-filled "0". Arm R is offline, so 0 holds by construction; mark
   it "0 (offline, by construction)" so it is not read as a result.

Fill-sheet sentences that are pasted into slots (MS-D, MS-E, MS-H, TR-7.1):
10. E60 disclosure: "E60's refusal rate of 1.0 is a design property, not a measured rate." States the value before the
    run. Neutral: "The documented design value of E60's refusal rate is 1.0; the measured rate is reported beside it."
11. E41 disclosure: "so its failure is a declaration error". Presupposes that the cell fails. Neutral: "so a failure of
    that cell would be a declaration error".
12. E15 disclosure: "A zero count therefore bounds only connections that last longer than the poll interval."
    Presupposes zero. Neutral: "A zero count, if seen, bounds only ...".
13. E31 disclosure: "E31's primary is not estimable because no command measures cross-track motif links". FS says
    "Confirm from the result file; do not assume." Neutral: "E31's primary was declared not estimable before the run
    ...; the status is taken from the result file."
14. E43 disclosure: "E43 was not run (holdout sealed)." and E63 disclosure: "E63 was not run (holdout sealed)". Confirm
    from RL first (FS says so); keep the past tense only after that.
15. E26 disclosure: "E26's bundle holds only the entries that ran (E43 and E63 are absent)." and E39 template "E43 and
    E63 not run (X8)". Same: confirm from RL.
16. E32 template: "{status} (part 1); part 2 not run (DEV 29)" and disclosure "part 2 cannot be measured". Declared, so
    acceptable; confirm from RJ before pasting.

Not flagged (rules or pre-run facts, not outcomes): E11 "discordant count 0 by construction"; E04 "Two plantings are
refusals" (V2:12, V2:55); E06 "identical run folders in the serial comparison" (pre-run runner check); E09 and E59
fixture scores; E08 "support needs zero losses" (a rule, but it uses the registered word "support"; see 4.3).

### 4.5 Suggested grouping for MS-I (no sheet fills it)

A suggestion only, to make MS-I a lookup after C-H are filled. It states no result.

| Pipeline step | Entries |
|---|---|
| plan | E05, E42, E50, E56, E57, E58 |
| structure | E02, E17, E29, E31, E32 |
| tools | E14, E34, E35, E36, E56 (offered, not used) |
| revision | E06, E08, E60 |
| metrics | E03, E04, E09, E10, E11, E39, E41, E44, E47, E48, E51, E52, E59, E64 |
| re-execution | E01, E07, E26, E46, E49, E65; E13 (provider stop census) |

E15 (network boundary) fits no step; it belongs beside MS 9 item 13.

## 5. Counts

- Sheets: 44 (42 offline, 2 paid). Slot units: 26.
- Offline sheets by main slot: MS-D 22, MS-E 17, MS-F 3. Paid sheets: MS-G 2.
- Sheets that fill no slot: 0. Sheet fields with no slot: 3 groups (arm B tool share; guard results for E10, E15, E59;
  E56 tool-call share).
- Slots no sheet fills: 9 (MS-B, MS-I, TR-7.2, RPT-3, RPT-T3b, RPT-T5, RPT-T6, RPT-T7, RPT-T8). Slots filled in
  part: 10 (MS-A, MS-C, MS-E, MS-T11, MS-J, RPT-4, RPT-T1, RPT-T2, RPT-T3, RPT-T4).
- Slots needing the exploratory verb rules: MS-E, MS-F, MS-G, RPT-T3, RPT-T4, RPT-T5, TR-7.1, TR-7.2, MS-I, MS-J, and
  MS-D for E44 and E46; guard rules for E10, E15, E59.
- Label mismatches: 3 (E08, E31, E43, E63 under MS-E's EA label; grades in or out of the main text; no not-run label).
- Wording that states or presupposes an outcome: 16 items (5 manuscript, 4 RP-031 report, 7 fill-sheet sentences).
