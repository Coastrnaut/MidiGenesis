# REV-16 placement: independent fact-check of the new manuscript text

Research, 2026-12-09 (EST). Checks the lines added to `docs/lab/paper/manuscript.md` in commit b2b39e3dc
(`git diff b2b39e3dc~1 b2b39e3dc -- docs/lab/paper/manuscript.md`), as logged in
[rev16-placement-log.md](rev16-placement-log.md). The manuscript was read as `git show b2b39e3dc:...`; line numbers
below ("ms:N") are from that revision. manuscript.md was not edited.

Sources read: earlier manuscript text; `paper/technical-report.md` ("tr"); `paper/novelty-matrix.md` ("nm");
[rev07-matrix-check.csv](rev07-matrix-check.csv) ("csv"); [rev08-toulmin.json](rev08-toulmin.json) ("tj");
`paper/candidate-studies.md` ("cs"); `deviations.md` on main, items 26-37 ("dev", line numbers of the main copy);
[rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) ("plan").

## 1. Result

| Block | Claims | Supported | Unsupported | Contradicted |
|---|---|---|---|---|
| §4.5 summary of items 26-35 | 10 | 10 | 0 | 0 |
| Table 1, four new columns (12 rows x 4) | 48 | 48 | 0 | 0 |
| Table 7 rows | 6 | 5 | 0 | 1 |
| §7.1 new sentences | 4 | 2 | 2 | 0 |
| §7.2 per-step paragraphs | 42 | 41 | 0 | 1 |
| §7.3 | 18 | 18 | 0 | 0 |
| §10.3 | 20 | 19 | 1 | 0 |
| **All** | **148** | **143** | **3** | **2** |

Findings by severity: **0 blockers, 3 major, 18 minor** (section 3).

- No sentence states an RC1 outcome. One sentence presupposes an RC1 property (F9), and one is time-bound by the
  running RC1 entries (F15).
- Verb-rule problems: F1 (exploratory association with no interval, against Section 5.8), F13 ("did not differ"), F14
  ("consistent with X, not with Y" states more than a post-hoc reading).
- Table 1: no cell is wrong against the novelty matrix. The REV-07 check has no availability cell, so the whole Code
  column (11 external rows) is unchecked by it (F3). Six validation cells and three evaluation details are also
  outside it (F4).

## 2. Claim register

S = supported, U = unsupported, C = contradicted.

### 2.1 §4.5 summary (ms:443-452)

| Claim | Class | Source |
|---|---|---|
| Item 26: old-vs-new comparison on development, synthetic, planted and intermediate inputs only | S | dev:209 |
| Open comparisons are deviations for 13 entries | S | dev:209 (E04, E07, E13, E56, E58, E15, E17, E32, E44, E49, E50, E51, E57) |
| Items 27, 28, 30, 31 record contact with registered material before the runs | S | dev:212, 215, 221, 224 |
| Guard run once by hand on one registered song, no statistic (E32) | S | dev:212 |
| Product test planted one of 672 registered positives; pass or fail on every test run (E04) | S (wording, F20) | dev:215; plan section 7 row 28 |
| Album loop ran 30 times on one registered brief; only exit codes seen (E31, E32) | S | dev:221 |
| Core test scored 2 of 288 registered pairs; logs left unread (E47) | S | dev:224 |
| Item 29: E32 part 2 declared not run before the freeze | S | dev:218 |
| Items 32-35: 600 s timeout, no resend; margin can only lower n; arm C on measured cost; model pinned by id | S | dev:227, 230, 233, 236 |
| None of these items reports an RC1 result | S | dev:209-236 (all "no outcome seen") |

### 2.2 Table 1 (ms:163-176)

All 48 new cells match nm sections 3a and 3b (nm:160-202). Cells for MidiGenesis match the manuscript (ms:6, 194,
246, 302-305, 357). Coverage by the REV-07 check (csv) differs by column:

| Column | Backed by the REV-07 check | Not backed by it (nm only) |
|---|---|---|
| Validation and repair | Libretto, ByteComposer (music21 tool box), Text2Score, M6(GPT)3, StruSpec/Decomposer/Okuda and Jo, WeaveMuse/MusicAgent, DAWZY, SeraEdit (via the csv "tools" and "edit transactions" cells) | ComposerX/CoComposer/ChatMusician ("No validator described"; CoComposer's revision agent), MuseCoco ("None"), IteraSong ("Target and argument checks"), ByteComposer's "ABC parser" and "voter module" |
| Persistent edit state | all 11 external rows (csv "edit transactions") | none |
| Evaluation | all 11 external rows (csv "evaluation") | details: ByteComposer "15 professionals", DAWZY "21 participants", StruSpec "checker validated" |
| Code | none (the csv has no availability cell) | all 11 external rows |
| MidiGenesis row | not in the csv (it checks the 16 external systems only) | all four cells rest on the manuscript |

The MidiGenesis Code cell ("Internal repository") differs from nm:137 and the nm 3b row ("Public repository"); it
matches ms:6 and the Reproducibility statement. The placement log records this choice (log section 5, item 3).

### 2.3 Table 7 (ms:630-637)

| Claim | Class | Source |
|---|---|---|
| 229 cells = 111 Claude, 118 Qwen; one answer per cell | S | ms:611-612 (54+55+2; 46+28+44); ms:625; plan 2.7 |
| 48 with no repair turn | S | ms:617; tr:1076 |
| 77 after one turn, the product's limit | S | ms:618; tr:1075-1077 |
| 58 after two turns; harness sent full diagnostics | S | ms:605-607, 618; tr:1078 |
| "the product sends codes only" | **C** | ms:607 and tr:1079: the product sends codes **and locations** (F6) |
| 183 accepted and replayed, conditioned; not a success rate | S | ms:622; ms:1084 (Section 9 item 4) |

### 2.4 §7.1 (ms:855-879)

| Claim | Class | Source |
|---|---|---|
| "both are observed counts on that build" | U | the negative paragraph also lists design limits (ceiling, truncated test), not counts (F8) |
| "The audit found defects at each stage" | U | no stage-by-stage source; X4 found no workspace defect (ms:530-537) (F7) |
| Parser fell back for 18 of 23 non-default names without notice | S | ms:503-505; ms:1033-1034 |
| 79 of 183 replayed plans held validated, ungenerated constructs | S | ms:686-687 |

### 2.5 §7.2 (ms:884-945)

| # | Claim | Class | Source |
|---|---|---|---|
| 1 | C04 stays open; its one matched-cost contrast is part of RC1 | S (presupposition, F9) | ms:20-22; ms:1087-1088 |
| 2 | Bhandari: ComposerX met key and time signature on every valid output; valid ABC on half the prompts | S (selective, F2) | tj:214, tj:244 |
| 3 | Ding: 81.03% compiled, 15.98% met every hard constraint | S | nm 3b StruSpec; csv StruSpec "evaluation" |
| 4 | Neither tests an LLM plan compiled by seeded engines | S | tr:80-84; nm 3a |
| 5 | Validator rejects syntax, name and range errors by construction, nothing more | S | ms:261-264 |
| 6 | 183 of 229 cells accepted | S | ms:611 |
| 7 | Of 46 failures, 37 output budget or tool protocol, 4 syntax | S (caveat missing, F10) | ms:612-614 (from the lost raw record) |
| 8 | 79 of 183 plans | S | ms:686 |
| 9 | Key adherence "higher in this sample" (exploratory association); 10, 10, 7, 4 vs none | **C** | counts S at ms:681-683; label and "in this sample" contradicted by ms:684-686 ("not a sampled effect") and ms:1018; plan 2.7 calls it descriptive (F1) |
| 10 | Every parser miss lies in two phrasings | S | ms:683-684 |
| 11 | Plan vs direct notes at matched budget untested | S | ms:1113-1117 |
| 12 | Theme Transformer repeated its theme without developing it | S | tj:515 |
| 13 | Dai, Yu and Dannenberg: interactions a repetition template misses | S (F11 on "trained systems") | tj:598 |
| 14 | Median 5 sections and 5 tracks; themes in 17-54 plans per arm | S | ms:700-702 |
| 15 | Energy-ramp ends and cadence goals validated, not generated | S | ms:259-260; ms:686-687 |
| 16 | Perceived structure untested (Section 9 item 9) | S | ms:1084 |
| 17 | Tool observations ground models in search and arithmetic settings | S | ms:769-770; tr:1308-1309 |
| 18 | Laban: generic tools damaged documents more | S | ms:771-772 |
| 19 | Role tools only read, analyse or propose; changes staged | S | ms:297-298 |
| 20 | 0 to 520 tool calls; diagnosis tool misled on 2 of 4 songs | S | ms:767-768 |
| 21 | All 28 Qwen-tools and 6 of 14 Claude-tools zero-repair plans made tool calls | S | ms:617; tr:1076 |
| 22 | Tool-grounded diagnosis arm did not run | S | ms:1113-1115 |
| 23 | Stechly: feedback content mattered little in three of four tasks; re-asking matched or beat it | S | tj:1848 |
| 24 | Olausson: test-validated self-repair gained little at matched budget | S | tj:1668 |
| 25 | One repair turn with codes and locations, then refusal; stale and locked commits refused | S | ms:194, 246, 357; ms:302-305 |
| 26 | X4 240 of 240 refused, 80 of 80 controls accepted | S | ms:530-537 |
| 27 | 48 / 77 / 58 with full diagnostics | S | ms:605-607, 617-618 |
| 28 | False refusals not measured (Sections 5.4, 10.2) | S (wrong reference, F12) | ms:540; ms:1036-1037 (8.2 item 5); 10.2 does not say it |
| 29 | Metrics capture selected constructs only | S | ms:325-326 |
| 30 | Proxy can rise while target falls | S | ms:759-760 |
| 31 | X6: five of five moved as predicted; two misassigned; accent alignment failed velocity invariance | S | ms:579-582; plan 2.7 |
| 32 | 11 failures over 36 synthetic pieces | S | ms:757-758 |
| 33 | X7 0.68 (0.64-0.71) vs 0.70 (0.66-0.74) | S (verb, F13) | ms:589-592 |
| 34 | Median abs(rho) <= 0.22, as chance predicts | S | ms:594-597 |
| 35 | Metric vs listener untested (8.2 item 16) | S | ms:1056 |
| 36 | 72 of 72 and 60 of 60 byte-identical | S | ms:475-476 |
| 37 | All 183 identical on rerun and to the recorded hash, 2 via re-encoding | S | ms:651-655 |
| 38 | Trisovic; Pimentel: dependencies and drift lead re-execution failures | S | ms:483-484; tr:799-800 |
| 39 | 10 changed core files may explain cross-build identity | S | ms:640-646; ms:1028 |
| 40 | Math-library dependence (8.2 item 10) | S | ms:1039-1042 |
| 41 | LLM step recorded, not shown repeatable | S | ms:1093-1094 |
| 42 | Located repair vs resample untested | S (time-bound, F15) | ms:1113-1117; registered RC1 entry E29 bears on it (cs:352) |

### 2.6 §7.3 (ms:950-990)

| Claim | Class | Source |
|---|---|---|
| X8 key and tempo counts reflect copying into metadata | S (F14) | ms:677-678 |
| Liu and Tang: best-of-8 reranking 0.160 to 0.393, 4B general LLM, no plan layer | S | tj:40, tj:64; tr:46 (ABC benchmark) |
| C01 falsifier | S | tj:42 |
| Structure may come from engines and profiles; no ablation (Section 9 item 8) | S | ms:1083 |
| C02 falsifier | S | tj:436 |
| Rajesh: models followed a tool's wrong stated conclusion | S | ms:773; tr:1312 |
| 0-520 calls reflect settings | S (F14) | ms:767 |
| C05 falsifier | S | tj:1494 |
| Gain may come from verification plus resampling (Stechly) | S | tj:1848 |
| X4 stale edits reverted every intervening commit | S | ms:538-539 |
| C06 falsifiers (both models; accepted revision failing a passed check) | S | tj:1850; tj:1943 |
| X6 passes may reflect what the engines place | S | ms:1003-1004 |
| Perturbation and re-serialisation confounded | S | ms:582-584 |
| C13 diagnostic-only falsifier | S | tj C13-R1 falsifier |
| C13 exploitation falsifier | S | tj C13-R3 falsifier |
| Cross-build identity reflects small code distance | S (F14) | ms:645-646 |
| C20 falsifier | S | tj C20-R1 falsifier |
| "No run has tested any of them" | S (time-bound, F15) | true of the completed runs in this report |

### 2.7 §10.3 (ms:1133-1163)

| Claim | Class | Source |
|---|---|---|
| Nothing registered, approved or funded | S | cs:6; cs:760 |
| Unit one brief; nested seeds, repairs, tracks, files; endpoints on realised notes by an independent checker | S (F19) | cs:48-52 ("one brief (or one album)") |
| CS-1 question; status: protocol drafted, paid family added only on an outcome-blind trigger | S | cs:248-250, 258-259 |
| CS-2 question; nested in CS-1 | S | cs:288, 294 |
| CS-3 question; needs a direct-notes arm and validator | S | cs:309-310; cs:528 |
| CS-4 question; 0 USD option | S | cs:327, 329 |
| CS-5 question | S | cs:350-351 ("hidden-oracle" became "independently checked") |
| CS-6 question | S | cs:372-373 |
| CS-7 question; precision only, rejected as confirmatory | S (F17) | cs:391, 393-394 |
| CS-8 question; needed before scoring | S (F18) | cs:408-412 |
| CS-9 question; 0 USD | S | cs:430, 432-433 |
| CS-10 question; 0 USD | S | cs:447, 449-450 |
| CS-11 question; working target; primary 0 USD | S | cs:465-471 |
| Status word "Kept" for nine candidates | U | the register says "CANDIDATE" (cs:288-447); "kept" appears nowhere as a status (F16) |
| Rejected designs list | S (F19 wording) | cs:535-557 |
| Album study about 45 USD per pair; 10 albums exceed the cap | S | cs:544 |
| No confirmatory design under 60 briefs | S | cs:55; cs:546 |
| RC1 may inform feasibility, mechanics, cost and variance, not the expected answer | S | cs:42-43; plan:201-202 |
| RC1 effect estimates for conservative power sensitivity only | S | plan:204 |
| alpha 0.025, power 0.80: about 40 briefs at d_z 0.5, about 111 at d_z 0.3 | S | cs:54-55 |

## 3. Findings and fixes

Each fix gives the exact old text (joined across line breaks; keep the file's wrapping when applying) and the
replacement.

### Major

**F1 (major; contradicted; verb rule). §7.2 Plan (ms:893-897).** The key contrast is labelled exploratory
association and "higher in this sample". The label needs an estimate and an interval; none is given. Section 5.8
(ms:684-686) and Section 8.1 (ms:1018) say the contrast is a deterministic property of parser coverage, "not a sampled
effect". Plan 2.7 calls it descriptive.
- Old: `*Exploratory association:* key adherence was higher in this sample for the LLM arms than for the parser: in paired prompts at seed 2026, the LLM arm alone met the stated key in 10, 10, 7 and 4 prompts and the parser alone in none (Section 5.8). *Post-hoc explanation:* the parser's key phrasing coverage may explain that contrast, since every parser miss lies in two phrasings.`
- New: `In per-protocol pairs at seed 2026, the LLM arm alone met the stated key in 10, 10, 7 and 4 prompts and the parser alone in none (Section 5.8); this is a count, not a sampled effect. *Post-hoc explanation:* the parser's key phrasing coverage may explain that contrast, since every parser miss lies in two phrasings.`

**F2 (major; selective literature). §7.2 Plan (ms:887-889).** The Bhandari sentence keeps the half that favours a
plan and drops that ComposerX met the key significantly more often than Text2Score's plan route (tj:214; tr:94).
- Old: `Bhandari et al. (2026) report that an LLM-only baseline (ComposerX) matched the requested key and time signature on every valid output but wrote valid ABC for only half the prompts, against a plan executed by a trained decoder.`
- New: `Bhandari et al. (2026) report that an LLM-only baseline (ComposerX) matched the requested key and time signature on every valid output, and the key significantly more often than their plan executed by a trained decoder, but wrote valid ABC for only half the prompts.`

**F3 (major; Table 1 not backed by the matrix check). Table 1 caption (ms:159-161).** The REV-07 check has no
availability cell, so all 11 external Code cells rest on novelty-matrix 3b alone. The caption gives no hint of this.
- Old: `(full table with roles, tools, edit transactions, evaluation and local models: technical report Table T1).`
- New: `(full table with roles, tools, edit transactions, evaluation and local models: technical report Table T1). The edit-state and evaluation cells were re-checked against the papers in REV-07; the code column and parts of the validation column come from the novelty matrix (GitHub API and paper reads, 2026-12-03) and were not re-checked.`

### Minor

**F4 (minor; Table 1 validation cells outside the check).** Covered by the F3 caption. If the caption is not changed,
re-check against the PDFs: ComposerX/CoComposer/ChatMusician, MuseCoco, IteraSong and ByteComposer validation cells,
and the counts "15", "21" and "checker validated". No text change beyond F3.

**F5 (minor; Table 1, MidiGenesis Code).** The cell differs from nm:137 ("Public GitHub repository"). The manuscript
cell is kept by the log's decision; the matrix should get a note at the next research pass. Manuscript fix, for
precision:
- Old: `Internal repository, MIT licence; release tag on hold`
- New: `Internal repository for this report, MIT licence; release tag on hold`

**F6 (minor; contradicted). Table 7 (ms:634).**
- Old: `the harness sent full diagnostics, the product sends codes only`
- New: `the harness sent full diagnostics with hints, the product sends codes and locations only`

**F7 (minor; unsupported). §7.1 (ms:868).**
- Old: `The audit found defects at each stage.`
- New: `The audit found defects in the engines, the metrics, the parser and the compiler.`

**F8 (minor; unsupported). §7.1 (ms:855-856).**
- Old: `The principal positive and negative findings stand side by side below; both are observed counts on that build.`
- New: `The principal positive and negative findings stand side by side below; both rest on observed counts on that build.`

**F9 (minor; RC1 presupposition). §7.2 intro (ms:885).** "matched-cost" presupposes that arm D matched arm C's cost in
RC1. The abstract says only that arm D was designed to match it, and deviation 34 changed arm C's admission.
- Old: `its one matched-cost contrast is part of RC1 (Section 6).`
- New: `its one registered contrast, arm C against arm D designed to match arm C's median cost, is held for RC1 (Section 6).`

**F10 (minor; missing caveat). §7.2 Plan (ms:892-893).** The failure reasons come from error strings in the lost raw
record (ms:612-614).
- Old: `of the 46 failures, 37 failed on the output budget or the tool protocol and 4 on syntax.`
- New: `of the 46 failures, 37 failed on the output budget or the tool protocol and 4 on syntax (by error strings from the lost raw record).`

**F11 (minor). §7.2 Structure (ms:903).** Dai, Yu and Dannenberg (2022) analyse real songs against deep generators; it
is not itself a trained system.
- Old: `These are trained systems, so they bear on MGL only by analogy.`
- New: `Both concern trained generators, so they bear on MGL only by analogy.`

**F12 (minor; wrong reference). §7.2 Revision (ms:926).** Section 10.2 does not mention false refusals.
- Old: `(Sections 5.4, 10.2).`
- New: `(Section 5.4; Section 8.2, item 5).`

**F13 (minor; verb rule). §7.2 Metrics (ms:933).** "did not differ" asserts a null.
- Old: `which did not differ from the 0.70 a random ranking gives in expectation (permutation 95% 0.66-0.74; Section 5.7).`
- New: `which lay inside the range of a random ranking (0.70 in expectation, permutation 95% 0.66-0.74; Section 5.7).`

**F14 (minor; post-hoc overreach). §7.3 (ms:955-956, 968-969, 987-988).** "Is consistent with X, not with Y" rules Y
out; the evidence does not.
- Old: `The X8 key and tempo counts are consistent with copying an instruction into plan metadata, not with a benefit of the plan layer (Section 5.8).`
- New: `The X8 key and tempo counts are consistent with copying an instruction into plan metadata, and so say nothing about a benefit of the plan layer (Section 5.8).`
- Old: `The range of 0 to 520 tool calls is consistent with settings, not task need, driving tool use (Section 5.11).`
- New: `The range of 0 to 520 tool calls is consistent with settings rather than task need driving tool use (Section 5.11).`
- Old: `Cross-build identity is consistent with the small code distance between the builds, not with robustness of the design (Section 5.8).`
- New: `Cross-build identity is consistent with the small code distance between the builds, and so says nothing about robustness of the design (Section 5.8).`

**F15 (minor; time-bound by RC1). §7.3 intro (ms:953) and §7.2 Revision (ms:925).** Registered RC1 entries, such as
E29 on located repair (cs:352), bear on these claims and are running.
- Old: `No run has tested any of them.`
- New: `No completed run in this report has tested any of them; registered RC1 entries that bear on them are held in Section 6.`
- Old: `that a located repair fixes more than an equal-budget resample is untested,`
- New: `that a located repair fixes more than an equal-budget resample is untested in this report (the registered RC1 entry E29 is held in Section 6),`

**F16 (minor; unsupported status word). §10.3 table (ms:1142-1152).** The register's status is "CANDIDATE".
- Old (nine cells): `Kept` at the start of the CS-1 to CS-6 and CS-8 to CS-11 status cells.
- New: `Candidate` in each of those nine places (for example `Candidate; nested in CS-1`).

**F17 (minor; omission). §10.3 CS-7 question (ms:1148).**
- Old: `compared with one agent at the same token budget?`
- New: `compared with one agent following the same role partition at the same token budget?`

**F18 (minor). §10.3 CS-8 status (ms:1149).**
- Old: `needed before any study scores metrics`
- New: `must finish before any paid study scores outcomes`

**F19 (minor; wording). §10.3 (ms:1137, 1156-1157).**
- Old: `In every candidate the unit is one brief;`
- New: `In every candidate the unit is one brief (or one album);`
- Old: `product metrics or an LLM judge as primary endpoints without an independent checker;`
- New: `product metrics as primary endpoints without an independent checker; an LLM judge as the primary endpoint;`

**F20 (minor; wording). §4.5 (ms:447).** Deviation 28 says "checked as pass or fail"; nobody is said to have looked.
- Old: `and its pass or fail was seen on every test run (E04).`
- New: `and its pass or fail was checked on every test run, with no statistic kept (E04).`

**F21 (minor; omission). §4.5 (ms:439-441, before the summary).** Main also holds items 36 and 37 (dev:239, 242).
Item 36 concerns RC1 paid cells. Add after "Table 11 also lists items 22, 23 and 25 beside the RC1 entries that cite
them.":
- New: `Item 36 (2026-12-09, on the main branch) records owner-approved extra paid cells of an RC1 exploratory supplement, fixed before any call and never pooled with registered estimates; item 37 records MIDI-lane spending on an unfrozen build, which is not evidence.`

## 4. Checks with no finding

- Every cited work is in the References list (ms:1219-1332), including Dai, Yu and Dannenberg (2022) at ms:1228 and
  Liu and Tang (2026) at ms:1275.
- Every section reference resolves, except F12.
- The 7.3 falsifiers match the tj falsifier fields for C01, C02, C05, C06, C13 and C20.
- The 10.3 power figures match cs:54-55.
- Line 1 banner: style only, no claim.
