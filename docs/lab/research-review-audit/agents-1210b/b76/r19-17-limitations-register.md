# R19-17: limitations and negative results register (outcome-blind)

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Nothing was built, run, sent, committed or
edited apart from this new file. No path containing "holdout" was opened, listed or searched. **Outcome-blind**: no
RC1 result file, `result_outcome` field, cells.jsonl status or rulings §55 was read. Where a source line holds a
result, it is cited by line only and its value is not repeated here.

Keys used below:

- **MS** = `docs/lab/paper/manuscript.md` at 5c60d73b0.
- **B46** = `agents-1210b/b46-limitations-draft.md` at 34f145ae9 (revision 2, 40 items).
- **REG** = `rc1-disclosure-register.md` at 34f145ae9 (items 7-57).
- **RUL** = `rulings-2026-12-10.md` at 531a64398 (method rulings only; §55 not read).
- **R18** = `rev18-reconciliation.md` at 6ebfbb92d.
- **B40** = `agents-1210b/b40-reuse-and-crosswalk.md` at 812556feb (provisional A-D classes; stands in for
  `r19-work/09-evidence-reuse-matrix.md`, which is blocked on T6).
- **B60** = `agents-1210b/b60-discussion-draft.md` at 2203c322b.
- **B44** = `agents-1210b/b44-manuscript-patch-queue.md` at c34ad0cd4; **B71** = `agents-1210b/b71-patch-log.md`.
- **STEER** = steering file copy (origin/round8/integ 6fad041ef), read-only.

All REG, RUL, B46, B40 and B60 paths are under `docs/lab/research-review-audit/`.

## Item text

R19-17 (STEER:819): "Limitations and negative results: make the internal report complete." Inputs: MS;
R18; `r19-work/09-evidence-reuse-matrix.md` (blocked on T6, so B40's provisional classes are used). Acceptance:
"Selection, route B, corpus gap, model drift, metric limits, reproduction and adverse findings each have
source/impact; no overstated evidence." Research's disposition (STEER:1051; `agents-1210b/b70/part-5-7-8-9-11.md:63`):
extend RP-192 (audit-proposed); B46 is the outcome-blind draft and adds §36, §38 and the route-B limits.

**Reading of "route B".** STEER:171 and STEER:454 use it for the RC1 tool arm, arm B, whose route stopped on a loop
limit; B40:92 classes R-1 (arm B) as C. STEER:727 also has a reuse class "B: technical or methods result". This
register reads "route B" as the arm B tool route. The reuse-class reading is covered by the B40 column in row 2.

## What was done

- Read B46 in full, MS section 8 (MS:1109-1206) and the status lines (MS:1-18), REG section 4 and its item headings,
  R18 section 3, B40 sections 1, 3-5, B60 section 11.3, and the B44/B71 rows for the limitation patches.
- Built one row per acceptance class (7 rows), then one row per further class that B46 or REG already carries (12
  rows). Total 19 rows.
- Checked each row's existing wording for overstatement against its evidence.
- Wrote outcome-free text proposals for the gaps (section "Additions needed"). No value that needs a release was
  filled.

## Register

Columns: **Class**; **Limitation** (one sentence); **Source**; **Impact** (claim or section); **B46 coverage** (item
and line, or "gap"); **Needs a released number?**; **Overstatement check**.

### Acceptance classes (7)

| # | Class | Limitation | Source | Impact | B46 coverage | Needs a released number? | Overstatement check |
|---|---|---|---|---|---|---|---|
| 1 | Selection | What is measured or reported was selected: X8 used only accepted plans; guards, reviser and ranking favour typical output; briefs and prompts were written by an AI agent that knew the hypotheses; later lines were designed after earlier results. | MS:1126-1131 (X8 accepted-only); MS:1172-1174 (item 13); B46:63-66 (item 3); B46:201-206 (item 30); B46:134-139 (item 17, selective reading) | C04, C06, C13 readings; MS 5.8, 6, 7.1; B60 11.2 | Covered in parts: items 3, 17, 30. Gap: 8.3 does not point back to MS 8.1's accepted-only scope or to MS item 13. | No. | MS:1172 is scoped ("this selection pressure is unmeasured"). No overstatement found. |
| 2 | Route B (arm B tool route) | Arm B's tool route ran under the registered tool-iteration bound and final-turn rule, so any B contrast measures that route as registered, not tool access in general; the per-protocol C vs B row is ruled not estimable. | RUL:254-255 (§20.7); B40:92 (R-1 class C, "tool bound and final turn need a new design"); STEER:171, STEER:454 (a route defect, "not evidence against tools"); MS:1286 | C05 (tools), RP-031 arm B rows, MS 6.2 and 10.3; the 400 USD study's primary | Partial: item 19 (B46:147-150) states only the per-protocol consequence. **Gap**: no item names the route bound as the limit or says it is not evidence against tools. | Yes for any count of cells that ended at the bound: **slot, fills after T6**. The rule itself needs no number. | B46:149 "no arm B cell has a plan" is a result-derived statement; keep it only if T6 releases it, else cite §20.7 by number. |
| 3 | Corpus gap | The raw MG-286 record behind X8 is lost; X8's repair-turn split and tool-call counts cannot be re-verified, and the regenerated X38 corpus is a new sample from a later build, not a restore. | MS:1196-1200 (item 17); MS:1362-1364; R18:52 (REV-04); REG:94 (K-COR), REG:118 (E13) | X8 (MS 5.8), E13, E56-E58, E48; C13, C18 corpus readings | Partial: item 4 (B46:67-70) says E13 and E56-E58 share the regenerated corpus. **Gap**: 8.3 does not state that RC1 corpus entries read a new sample, not the X8 corpus. | No. | MS:1196-1200 is accurate. No overstatement found. |
| 4 | Model drift | One pinned model id per line, but the provider can change behaviour behind an id over time, hosted outputs vary even at temperature 0, X8 used one older version per model, and E13's regenerated corpus may come from a later model snapshot. | MS:953 (Table 11 row 35, pinned id); MS:1225-1227 (claim not made 10); MS:1133-1135 (X8 "one version of each model"); REG:118 (E13 "possibly a later model snapshot"); B46:71-75 (item 5, R-2 drift confounded with effort) | C20 determinism scope; all paid lines; comparison of RC1 with the 400 USD study | Partial: item 7 (B46:81-84) and item 5. **Gap**: no item says that the same id may not mean the same model later, or that RC1 and the next study are not comparable on the model step. | No. | B46:81 "one pinned model id" is accurate. No overstatement found. |
| 5 | Metric limits | Every metric is symbolic and product-defined, none has listener evidence, several read the plan, SMF export drops fields some metrics read, the key verdict passes C major on no evidence, known defaults enter as values, and two different composites exist. | MS:1115-1124; MS:1154-1155 (item 4); MS:1187-1195 (item 16); REG:219-231 (top caveats 1-3, 6); B46:88-94 (items 8, 9) | C13, C16, C14; every primary using KEY, C_F or C_W; E09, E10, E44, E59, E64 | Partial: items 8, 9, 16. **Gap**: REG's top caveats (key verdict, defaults as values, C_F vs C_W, SMF composite change) are not in 8.3. | No for the caveats. Per-entry effect of each caveat: slot, fills after T6. | MS:1194-1195 says the owner session "gives one listener's counts": see row 12. |
| 6 | Reproduction | Every run used one host; same-host recomputation (step W) is repeatability, not reproduction; the build is not byte-reproducible (7 of 8 tool binaries differ on rebuild); no independent group exists; the Linux and macOS legs have not run. | MS:1148 (item 1); MS:1225-1232 (claims not made 10-11); MS:1370-1374; R18:61 (REV-13); B46:191-194 (item 27) | C20; MS reproducibility statement; XC-17, XC-19, XC-32 | Partial: item 27. **Gap**: item 27 does not say the build is not byte-reproducible. | Leg status: **slot, fills after T6** (B46:192-193 already marks it). | MS:1362-1363 and MS:760-763 say a same-team repetition "reproduced" the results "byte for byte"; both rest on a working note that MS itself says is not in the repository. Weak evidence; mark it as unverifiable or drop it. |
| 7 | Adverse findings and negative results | RC1 surfaced adverse process and product findings (stats mislabel, a guard stopping an entry, not-run entries, readiness gaps, a silent offline fallback, a tools flag that changes the offered set, a truncated paid line), and its null or negative results must be reported with the same weight as positive ones. | B46:113-130 (items 13-15); B46:184-187 (item 26); B46:210-215 (item 31); B46:260-275 (items 39, 40); MS:851-856 (5.10 earlier negatives); STEER:727 ("nulls count equally" under class A); B60 11.3 | MS 5.10, 5.11, 6, 7.1, 8.3; C05, C18 | Covered for the process findings. **Gap**: no item states the reporting rule that nulls and negatives get equal prominence in 6 and 7.1. | The negative or null RC1 results themselves: **slot, fills after T6**. | No overstatement found in B46. MS 5.10 is scoped ("read here as exploratory"). |

### Further classes already in B46 or REG (12)

| # | Class | Limitation | Source | Impact | B46 coverage | Needs a released number? | Overstatement check |
|---|---|---|---|---|---|---|---|
| 8 | Newcombe mislabel (§36) | The stats code computes method 8 under the label "method 10"; no registered RC1 entry calls it; the post-RC1 T1 interval is re-reported under true method 10. | RUL:678 (§36 heading); RUL:790 (§40); REG:990 (item 35); REG:1174 (item 43) | T1, T1b, RR; MS Slot K; the 400 USD oracle row | Item 13 (B46:113-118) | The re-reported T1 value: stays in §36 item 3, not restated. | None found. |
| 9 | Validity guard stopped E52 (§38) | E52 is not_run because its registered guard refused the cluster bootstrap; no estimate; no check compared method minimums with planned n before sealing. | RUL:719 (§38 heading); REG:1020 (item 36); B40:85 (E52 class C) | E52's claim row; Holm family (p = 1) | Item 14 (B46:119-122) | Cluster count stays in §38, not restated. | None found. |
| 10 | Not run and not estimable | E43, E63, E32 part 2 declared not run; E32 frozen run not_run; E31 primary and C18-R2 not evaluated in RC1; E44 not_run of record. | B46:123-130 (item 15); B46:246-252 (item 37); REG:763 (item 21); REG:1123 (item 42); REG:1455 (item 57); RUL:1243 (§68) | C18, C13; Holm m = 17 | Items 15, 37 | Final not_run list: **slot, fills after T6** (B46:126-127). | B46:59 "All RC1 offline entries, RP-031 and the paid supplement ran on the frozen build" (item 2) reads as if every entry ran. E43 and E63 never ran and quiet-window entries are pending. Reword to "every RC1 run used the frozen build". |
| 11 | Arms equal by construction; bundled lines | E31 arms B and C realise the same songs; lane O changes several settings at once. | B46:76-80 (item 6); B40:85, B40:104 | C18; O line | Item 6 | No. | None found. |
| 12 | One listener; packet on a Round 8 build | The only planned listening is one blind owner session on a Round 8 packet build; it validates no metric and may not run. | B46:101-105 (item 11); B46:229-235 (item 34); REG:944 (item 32); REG:1278 (item 47) | MS status line, MS 8.2 item 16, C13 | Items 11, 34 | Whether it ran and its counts: **slot, fills after T6**. | **MS:1194-1195** "the owner's one blind session ... gives one listener's counts" states the session as done. MS:9 still says "no listening". The two contradict, and B46:103 marks the session status as after T6. Change MS:1194-1195 to "is planned" until T6. |
| 13 | Unrecorded fields and inferred caps | Turns per role loop, the role on each send and a budget-token counter are not recorded; T2 caps are inferred as an upper bound. | B46:106-109 (item 12); RUL:657 (§35), RUL:817 (§41) | T2; next-study observability | Item 12 | No. | None found. |
| 14 | Outcome-blindness exposures | Definitions were fixed during runs; four agent glimpses of outcome fields are disclosed; no registered rule changed after them. | B46:140-146 (item 18); B46:216-222 (item 32); REG:1246 (item 46); REG:1403 (item 54); REG:1423 (item 55) | All RC1 analysis rulings | Items 18, 32 | No. | B46:221-222 is honest ("We cannot prove ..."). None found. |
| 15 | Deviations, drivers, key switches | Deviations grew during runs; drivers changed after protocols froze; a key-2 credit refusal was missed, and 22 rows were rerun as attempt 2. | B46:154-173 (items 20, 21, 23); REG:880 (item 28); REG:909 (item 30) | MS 4.5, Table 11; paid lines | Items 20, 21, 23 | Later switches and new deviations: **slot, fills after T6**. | None found. |
| 16 | Cost: booked vs billed; unreconciled gap | Worst-case booking differs from billing; a share-minus-ring gap is partly unexplained. | B46:174-179 (item 24); B46:236-240 (item 35); REG:551 (item 10); REG:1055 (item 38); RUL:1145 (§62) | MS 8.2 item 12; cost statements | Items 24, 35 | Per-send reconciliation: **slot, fills after T6**. | MS:1171 "beyond the recorded spend" is fine, but it should point to B46 item 35's open gap. |
| 17 | Route-failure classification (§20.6, §65) | A provider error after a proposed plan counts as a route failure, not a plan refusal, by rule. | B46:241-245 (item 36); RUL:241 (§20.6); RUL:1188 (§65) | Arm C tallies | Item 36 | No. | None found. |
| 18 | Silent offline fallback | A truncated role answer falls back silently to the offline generator; songs called model-written may hold offline parts. | B46:267-275 (item 40); REG:1438 (item 56); RUL:1276 (§70) | Every paid line that scores model output | Item 40 | Per-line truncated-role counts: **slot, fills after T6**. | None found. |
| 19 | Tools flag; lane O load; study redesign | "Tools" depends on `--rich-tools`; lane O ran beside the frozen lines; the 400 USD endpoint was redesigned. | B46:260-266 (item 39); B46:223-228 (item 33); B46:253-259 (item 38); REG:227 (top caveat 4) | C05; timing entries; MS 10.3 | Items 33, 38, 39 | No. | B46:257-258 states research's position, labelled "not yet an owner decision". None found. |

**Row counts.** 19 rows: 7 acceptance classes, 12 further classes. Rows with a gap in B46: 7 (rows 1-7, all partial
coverage). Rows with a slot that fills after T6: 9 (rows 2, 5, 6, 7, 10, 12, 15, 16, 18); row 8's and row 9's values stay
in their rulings and are not slots. Overstatement findings: 4 (rows 6, 10, 12, and the B46:149 caution in row 2), plus one pointer note (row
16).

## Additions needed (outcome-free text proposals)

These are proposals for the research lead. None is applied. Each is written so that it holds whatever the results are.

**To B46 section 2 (Section 8.3 draft)**

1. **New item, route B.** "Arm B's tool route ran under the registered tool-iteration bound and final-turn rule. Any
   statement about arm B describes that route as registered, not tool access in general. The per-protocol C vs B row
   is not estimable by ruling (§20.7). A route fix is planned for the next study. **[after T6: the count of arm B
   cells that ended at the bound, from the released records.]**" Source: RUL §20.7; B40:92; STEER:454.
2. **New item, corpus gap.** "The X8 plans came from the MG-286 record, which is lost; X8's counts stand as recorded
   but cannot be recomputed (Section 8.2, item 17). The RC1 corpus entries (E13, E48, E56-E58) read the regenerated
   X38 corpus, a new sample from a later build, never pooled with the X8 census." Source: MS:1196-1200; REG:94, :118.
3. **New item, model drift.** "Each paid line used one pinned model id on its run dates. A provider can change a
   model's behaviour behind an id, and hosted outputs vary even at temperature 0. X8 used one older version per model,
   and the regenerated corpus may come from a later snapshot. RC1 and the next study are therefore not comparable on
   the model step." Source: MS:953, :1133-1135, :1226-1227; REG:118.
4. **Extend item 8 (metrics).** Add: "Four register caveats apply to named entries: the key verdict passes C major on
   no evidence; known default values enter as measured; two composites (C_F, C_W) exist and each report names one;
   E59's composite changes meaning on the SMF route (register section 4, items 1, 2, 3, 6)."
5. **Extend item 27 (reproduction).** Add: "The build is not byte-reproducible: a rebuild of the same commit gave
   different bytes for 7 of 8 tool binaries, so the frozen bin-root bytes are the only exact identity." Source:
   MS:1370-1371.
6. **New reporting rule, negative results.** "Null and negative RC1 results are reported in Sections 6 and 7.1 with
   the same prominence as positive ones. **[after T6: the list of null and negative results.]**" Source: STEER:727;
   R12-M7 (`rev-integration-log-2.md:22`).
7. **Reword item 2's first sentence** to "Every RC1 run used the frozen build 3190b5597" (row 10).
8. **Item 19's "no arm B cell has a plan"**: cite §20.7 by number and keep the count out until T6 releases it (row 2).
9. **Refresh section 0's line map**: it points at MS 05f1cd502 (`## 8. Limitations` at :1103); at 5c60d73b0 it is at
   MS:1109 and SLOT J is at MS:1204.

**To the manuscript (through the B44 queue, lead applies)**

10. MS:1194-1195: change "gives one listener's counts" to "is planned; if it runs, it gives one listener's counts".
    Keep MS:9 "no listening" until T6 (B46 section 1 consistency edit (a)).
11. MS:1362-1363 and MS:760-763: qualify "reproduced those results byte for byte" with "(not verifiable: the working note is not in
    the repository)", or drop the sentence.
12. B44 Q30 (b7 M27, items 20-21 after SLOT J) is still skipped (B71:61, depends on Q01). B46 replaces SLOT J with a
    pointer to 8.3 (B46:39-40). The lead picks one. Both together would number 8.2 and 8.3 twice.

**To the disclosure register (REG)**

13. REG has items for §36 (item 35, REG:990) and §38 (item 36, REG:1020). It has no outcome-free route-B item; the R-1
    item (REG:491) holds a result. Add one outcome-free item with the text of proposal 1, filed in Part A.

## T2/T3 split note

Per `agents-1210b/b70/part-1-6-10.md:111-116`, T2 is the manuscript and T3 the technical report. Proposed split:
limitations (rows 1-7 and 10-12, 18) go to T2 Section 8.3 and Section 11 (B60); per-entry disclosures (rows 8, 9,
13-17, 19, and the REG items) go to T3 with a one-line pointer from T2. **The lead decides.** No placement here is
final.

## Sources (file:line, commit)

- STEER:171, :454, :727, :819, :1051 (origin/round8/integ 6fad041ef, scratch copy).
- `agents-1210b/b70/part-5-7-8-9-11.md:63` (74fb36f0c); `agents-1210b/b70/part-1-6-10.md:111-116` (26a72d88f).
- B46:39-40, :56-275, :277-287 (34f145ae9).
- REG:94, :118, :219-231, :491 (cited, not quoted), :551, :763, :880, :909, :944, :990, :1020, :1055, :1123, :1174,
  :1246, :1278, :1403, :1423, :1438, :1455 (34f145ae9).
- RUL:241, :254-255, :657, :678, :719, :790, :817, :1145, :1188, :1243, :1276 (531a64398).
- MS:1-18, :851-856, :953, :1109-1206, :1226-1232, :1286, :1362-1374 (5c60d73b0).
- R18:52, :61 (6ebfbb92d). B40:23-30, :85, :89-104, :115-127 (812556feb). B44:111 (c34ad0cd4). B71:58-61.
- `docs/lab/research-review-audit/ledger-audit-2026-12-09.md:61` (RP-192, 010fd163d).

## Acceptance check

| Acceptance words | Met now? | Note |
|---|---|---|
| Selection has source/impact | Yes | Row 1. |
| Route B has source/impact | Partly | Row 2 has the rule and its source; the cell count is a T6 slot. |
| Corpus gap has source/impact | Yes | Row 3. |
| Model drift has source/impact | Yes | Row 4; B46 needs proposal 3. |
| Metric limits have source/impact | Yes | Row 5; per-entry effect is a T6 slot. |
| Reproduction has source/impact | Partly | Row 6; leg status is a T6 slot. |
| Adverse findings have source/impact | Partly | Row 7; the process findings are in, the negative RC1 results are T6 slots. |
| No overstated evidence | Not yet | Four findings (rows 2, 6, 10, 12) wait on the edits in proposals 7, 8, 10, 11. |
| Output `r19-work/17-limitations.md` | No | This draft is its input; the evidence-reuse matrix (R19-09) is blocked on T6. |

**Overall: partial.** Every class has a source and an impact. The draft is not complete until the T6 slots are filled
and the four overstatement edits are applied.

## What remains after T6

- Fill the 9 slot rows named above from released records only (arm B bound count, not_run list, listening status,
  leg status, truncated-role counts, per-send cost reconciliation, later key switches and deviations, null and negative
  results).
- Replace B40's provisional classes with the final R19-09 matrix and recheck rows 1, 2 and 10.
- Apply proposals 1-13 through the lead's serial patch pass (B44 and B71), then rerun the REV-17 check on the filled
  text (XC-25).
- The lead decides the T2/T3 split and the SLOT J vs 8.3 choice (proposal 12).
