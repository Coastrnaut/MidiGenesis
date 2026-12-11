# Independent review: manuscript changes of 2026-12-09 (b2b39e3dc..c11dd3f4f)

Reviewer: independent research reviewer, fresh read. Scope: every changed sentence in
`docs/lab/paper/manuscript.md` between b2b39e3dc and c11dd3f4f (`git diff --word-diff`). Line numbers ("ms:N") are
lines of the manuscript at c11dd3f4f. The manuscript was not edited.

Sources read: rev14-new-study-protocol-draft.md ("prot"), study400-funding-triggers.md ("trig") and amendments
001-004 ("am1".."am4"), docs/lab/paper/candidate-studies.md ("cs"), h2-h3-power-check.md ("pow"),
rev13-reproduction-plan.md ("r13"), deviations.md on origin/main at eaaf3d76d, items 26-40 ("dev"),
docs/lab/paper/technical-report.md ("tr"), and rev16-factcheck-recheck.md / rev16-placement-factcheck.md for the
Table 1 caption.

## Counts

| Severity | Count |
|---|---|
| Blocker | 0 |
| Major | 1 |
| Minor | 12 |

No changed sentence states, presupposes or predicts an RC1 or reproduction outcome (check b). No figure differs from
its source (check d). No same-host step is called independent, and A-ind is never called an independent group
(check c). The one major finding is an overclaim about what the planned macOS leg would test.

## Checked and supported (no finding)

- Status and Section 1 (ms:9-13, 22-27, 74-76): 28 USD pilot (am1), staged plan, outcome-blind triggers (trig §1-2),
  narrower questions (prot §1). Supported.
- Thesis clause (ms:107-108): "none run" matches r13 table (no step complete). Supported.
- Section 4.5 (ms:453-464): E04 wording matches dev item 28 ("checked as pass or fail on every test run; no
  statistic was kept"); items 36 and 37 match dev:239, dev:242.
- X4 (ms:538-539): "kept within 1-127"; "made no velocity change" match tr:886.
- X5 (ms:560): 2,505 of 57,529 canonical note events of all 24 projects match tr:929.
- Table 7 and Section 7.2 Revision (ms:645, 937-940): "with hints", "codes and locations" match tr:1079, tr:1743.
  E29 is the located-repair entry (experiments.md:482, C06-R1; round7-research-design.md row 5).
- Section 7.2 Plan (ms:902-908): Bhandari wording matches tr:93-94. "per-protocol pairs ... a count, not a sampled
  effect" matches ms:710-714 as cited by rev16 F1.
- Section 7.2 Metrics (ms:947-949): 0.70, 0.66-0.74 match ms:601-603 and tr:1019-1030 (0.663-0.737).
- Section 7.3 C20 (ms:1005-1007): correct; W is same binary but same host, Linux and macOS are other builds.
- Section 9 item 11 (ms:1111-1113): "an independent host, not an independent group" matches dev item 39.
- Section 10.3 design text (ms:1159-1172): F1/F2 split, Holm m = 2, H1 secondary (prot:29-34), 10 dev briefs,
  T1-T6 inputs (trig §4), "never an arm contrast" (trig §3), n 100-150 (prot:450), "F1 keeps its full brief count"
  (trig §1). Supported.
- Section 10.3 table: CS-1, CS-2, CS-3/5/6, CS-7 ("following the same role partition", cs:420-421), CS-8 ("must
  finish before any paid study scores outcomes", cs:435-436), CS-11 (cs:494-495). Supported.
- Rejected designs (ms:1189-1195): each item is in cs §5 (cs:573-594), including "n above 150", "a second paid study
  beside option 3" and "using any 400 USD study primary to decide whether to add the paid family" (with cs §10:
  "any primary or secondary outcome").
- "What RC1 may inform" (ms:1197-1206): allowed and forbidden RC1 fields match trig §6; d_z figures match prot §12
  table; H2 0.26/0.38, H3 0.19/0.29 match prot:483-484 and are reproduced by pow:55, pow:60; F1 0.35 at n = 100
  matches prot:489-490.
- Reproducibility statement (ms:1224-1235): order (r13:5, dev item 40), W (dev item 40, r13:20), Linux legs
  A-L1..A-L3 (dev item 38, r13:21, r13:48-53), A-ind label and patch rule (dev item 39, r13:22). Supported.

## Major

### M1. Section 9 item 10 says the macOS leg "would test the single-machine part"

- **Line.** ms:1109-1110.
- **Quote.** "The planned macOS A-ind leg (deviation item 39) would test the single-machine part only once run; it
  has not run."
- **Problem (a, c, e).** Item 10 limits this report's determinism claim, which rests on the X1 and X8 censuses
  (ms:1003-1005). A-ind does not rerun X1 or X8. Its legs M-L1 to M-L3 use dev fixtures, the stored RC1 outputs and
  the RC1 offline entries (r13:22, r13:48-53; no X1, X8 or census row in r13). It also uses its own build on another
  OS, CPU architecture, compiler and standard library, under cross-architecture tolerances (dev item 39). So it
  cannot isolate "the single-machine part": machine, build and architecture change together, and a pass within
  tolerance is not the byte-identical determinism item 10 is about. Section 7.3 says this correctly (ms:1006-1007:
  A-ind "uses its own unpatched build with cross-architecture tolerances" and is not "this same-binary test"), so
  item 10 contradicts it.
- **Source evidence.** dev item 39 (dev:248): "differs from the Windows record in OS, CPU architecture (arm64),
  compiler (Apple clang) and standard library (libc++), so floating-point values are compared under the
  cross-architecture tolerances". r13:49-53: inputs are dev fixtures and the 40 RC1 offline entries.
- **Proposed replacement.** "The planned macOS A-ind leg (deviation item 39) has not run. It would not test this
  limit directly: it reruns RC1 offline entries, not X1 or X8, on another build and CPU architecture, under
  tolerances, not byte identity."
- **Related (minor, same root).** ms:1233-1235, "Only the macOS leg, once run, bears on the single-machine limit
  (Section 9, item 10)". "Bears on" is softer but carries the same link. Proposed: "Only the macOS leg runs on a
  second machine. It changes the build and architecture too, and it does not rerun X1 or X8, so it would not settle
  the single-machine limit of Section 9, item 10."

## Minor

### m1. Section 10.3 says no money is "committed" beyond the pilot, but the pilot is approved, not committed

- **Line.** ms:1159-1160. **Quote.** "no money is committed beyond a paid pilot of up to 28 USD."
- **Source.** prot:18-19 "No budget is committed now"; trig §8 "Approved cap: up to 20 USD" (raised to 28 by am1);
  trig §2 step 3 and §8: budget activation at P08 (O17) and "No paid call before O17".
- **Proposed.** "No money is committed. The owner approved a cap of up to 28 USD for a paid pilot, to be spent only
  after budget activation (O17)."

### m2. "decide once, by arithmetic" omits the owner's accept-or-release step

- **Line.** ms:1167-1168. **Quote.** "Six outcome-blind triggers (T1-T6), sealed before A5, then decide once, by
  arithmetic and before the withheld briefs are opened, between full F2, H2 alone and no F2, and whether D is added."
- **Source.** trig §7: "The owner either accepts the outcome the table gives or releases the money. The owner may not
  fund more arms or a larger n than the table gives."
- **Proposed.** "Six outcome-blind triggers (T1-T6), sealed before A5, give one outcome by arithmetic before the
  withheld briefs are opened: full F2, H2 alone or no F2, with or without D. The owner may accept that outcome or
  release the money, never widen it." (Also splits a 38-word sentence.)

### m3. CS-11 row and the D sentence leave out that D never runs without F2

- **Lines.** ms:1166 ("A paid planner arm D for F1 is held until A5.") and ms:1187 (CS-11 row: "added only if T6 and
  D's own pilot conditions hold").
- **Source.** trig §1 item 4: "D never runs under outcome 3"; trig §5: "never funds D without F2".
- **Problem.** A reader can take D as an add-on to the free F1 that could run when F2 is released.
- **Proposed (row).** "... paid arm D held until A5 and added only if F2 is funded and T6 and D's own pilot
  conditions hold."

### m4. Power figures in Section 10.3 do not name their alpha level

- **Line.** ms:1201-1205. **Quote.** "H2 about 0.26 at n = 100 and 0.38 at n = 150, H3 about 0.19 and 0.29" and
  "(central power 0.35 at n = 100)".
- **Source.** prot:433 and pow:49-50: the H2/H3 figures are single-test power at two-sided alpha 0.025 (Holm step 1,
  a lower bound); prot:489: F1 is exact McNemar at alpha 0.05.
- **Problem.** The paragraph mixes two alpha levels without saying so. Readers may compare 0.35 with 0.26 directly.
- **Proposed.** "... H2 about 0.26 at n = 100 and 0.38 at n = 150, H3 about 0.19 and 0.29 (each at two-sided α 0.025,
  the first Holm step) ... (central power 0.35 at n = 100, exact McNemar at α 0.05)."

### m5. "refusal shares" can be read as lock refusals

- **Line.** ms:1197-1198. **Quote.** "RC1 cost per cell, refusal shares and within-arm test-retest may appear only as
  labelled sensitivity rows".
- **Source.** trig §6: "the share of cells refused by the request guard, per arm" (cost guard refusals, not
  `ws.service.locked`). T4 reads lock refusals from the pilot only.
- **Proposed.** "RC1 cost per cell, the share of cells the request guard refused (a cost refusal, not a lock
  refusal) and within-arm test-retest may appear ..."

### m6. Section 10.3 is labelled "untested hypothesis throughout" but now states design facts

- **Line.** ms:1159. **Quote.** "This subsection is untested hypothesis throughout."
- **Problem (e).** The subsection now reports approved decisions, sealed triggers and power arithmetic. Those are
  design facts, not hypotheses. The label conflicts with the paragraph that follows it.
- **Proposed.** "The questions in this subsection are untested hypotheses. The design facts below describe a plan; no
  part of the study has run."

### m7. Section 10 intro says the 400 USD study includes none of 10.1-10.2, which is too broad for 10.2 item 3

- **Lines.** ms:1131-1132; ms:1151.
- **Quote.** "The planned 400 USD study does not include them (Section 10.3)"; item 3 "Score realised (not declared)
  attributes and the sections and chords a brief requests."
- **Source.** prot §4.2 (prot:223-226): scope checks are scored on realised notes and include "presence of a named
  chord at a named bar"; cs:299 ("endpoints would be measured on realised notes").
- **Proposed.** "The planned 400 USD study does not run these arms or reruns (Section 10.3). It scores its own
  endpoints on realised notes, which touches item 3 only for its own briefs."

### m8. Section 4.5 summary stops at item 37; items 38-40 are cited later but never introduced

- **Lines.** ms:450 ("Items 26-31 (2026-12-08) and 32-35 (2026-12-09, on the main branch) concern the RC1 runs") and
  ms:453 heading "Summary of items 26-35", which now also covers 36 and 37.
- **Source.** dev items 38-40 (dev:245-251), cited at ms:676, 1110, 1226-1231.
- **Proposed.** Rename the heading "Summary of items 26-37" and add: "Items 38-40 (2026-12-09) fix the planned
  reproduction order and steps; see the reproducibility statement. None has run."

### m9. Table 7 source cell versus Section 7.2 on the syntax count

- **Lines.** ms:642 (Table 7: "Failed, no plan (37 without diagnostics; 4 syntax, 3 names, 2 other) | 46 | committed
  results") and ms:906 ("4 on syntax (by error strings from the lost raw record)").
- **Problem (e).** The new 7.2 wording (correct, ms:619-622) says the breakdown came from the lost raw record; Table 7
  gives "committed results" as the source for the whole row. The total 46 is committed; the breakdown is not.
- **Proposed (Table 7 source cell).** "committed results (total); breakdown by error strings from the lost raw record".

### m10. The X8 sentence on step W may suggest W re-checks X8

- **Line.** ms:675-676. **Quote.** "The planned step W (reproducibility statement; deviation item 40) is likewise a
  same-host repeatability check, not an independent reproduction."
- **Source.** dev item 40 and r13:20: W recomputes "every reported RC1 number from the stored outputs". It does not
  touch X8.
- **Proposed.** "The planned step W (reproducibility statement; deviation item 40) covers RC1, not X8, and is also a
  same-host repeatability check, not an independent reproduction."

### m11. Present tense for steps that have not run

- **Lines.** ms:1112 ("every planned step ... is run by the same team"); ms:1226-1231 ("it recomputes", "Linux Track
  A ... runs on the same host").
- **Problem (b, mild).** The statement says none has run, but the present tense reads as a report of runs.
- **Proposed.** "would be run by the same team"; "it would recompute"; "Linux Track A ... would run on the same
  host".

### m12. Readability: long sentences and undefined shorthand

- **ms:105-111, Thesis.** One sentence of about 119 words; tonight's clause made it longer. Proposed: end the
  sentence after "repeatability in ACM's terms, not reproduction by others)" and move "The planned Windows, Linux and
  macOS steps, none run, are listed in the reproducibility statement." to its own sentence after the thesis.
- **ms:9-11, Status.** 44 words. Proposed: "The registered primary question is not answered here. The later study under a
  400 USD hard cap (the "400 USD study") does not take it up either. It asks narrower questions ..."
- **ms:1226-1231, reproducibility statement.** Two sentences of 45 and 65 words. Proposed: split the W sentence after
  "deviation item 40)", and give the three Linux legs as their own sentence: "It has three legs: dev fixtures,
  recomputation from the stored outputs, and offline re-execution of the RC1 offline entries."
- **ms:168-171, Table 1 caption.** 62 words, and "15 professionals, 21 participants, checker validated" names
  details without their systems. Proposed: "(except three details: ByteComposer's 15 professionals, DAWZY's 21
  participants and StruSpec's 'checker validated')", and split before "the code column".
- **ms:1161, "native".** "native basic regeneration" is not defined in the manuscript. Proposed: "engine-only (no
  model) basic regeneration (B)".
- **ms:1146-1148, 10.2 item 1.** 43 words. Proposed: "Run the blocked provider arms (...) under a separately
  approved cap. Use matched budgets, several runs per cell, pinned model versions and the product's repair limit.
  The 400 USD study does not include them."
