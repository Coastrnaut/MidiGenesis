# Manuscript vs the committed 400 USD study design: consistency check

Date: 2026-12-09 (EST). Independent reader, research. Read only. The manuscript is not edited.

Manuscript read: `docs/lab/paper/manuscript.md` at 1bda1bbfc (status block, abstract, Section 1 "What this report
answers", Section 7, Section 9 item 20, Section 10 including 10.3, and every "400 USD study" mention).

Design sources (research/paper, committed):
- `research-review-audit/rev14-new-study-protocol-draft.md` (rev 2026-12-09c) as committed at b889f1ced, "REV-14" below.
  Line numbers are from that commit. The working tree had uncommitted edits to this file during the check; they were
  not used;
- `research-review-audit/option3-400-proposal.md`, last sections ("Pilot within the 20 USD cap", "T1 grid");
- `research-review-audit/study400-funding-triggers.md` (sealed at aa9786350), "triggers" below, with amendments
  001-004;
- `paper/candidate-studies.md`, sections 4, 5, 10, 11 and the "decided" entries at the end, "register" below.

No run output was read. No RC1 outcome is stated or predicted. out/ was not opened or searched.

## Decided facts used as the yardstick

| Fact | Source |
|---|---|
| F2 primary is H2 (S vs W on E) and H3 (S vs S-nolock on E), Holm m = 2. H1 (P, S vs W) is a tested secondary. Owner: "H2 and H3 (Recommended)" | REV-14 lines 29-32; register "O01 decided" |
| Staged study. No budget committed now. Paid pilot up to 28 USD on 10 dev briefs, after X06 | REV-14 lines 17-26, 481; amendment 001 lines 7-10; amendment 002 lines 7-11 |
| Outcome-blind triggers T1-T6 decide Full F2, H2 alone or Release, and D, once, before the withheld set is opened | triggers lines 19-30, 150-178, 201-211 |
| n is set by T1; 100-150 when F2 is funded. F1 keeps its full brief count in every outcome | triggers lines 21, 80-81; REV-14 line 406 |
| Arm D is held until A5 (the free nine-brief native pilot); D is added only by T6 and D's own conditions | REV-14 line 21; triggers lines 136-164; register line 752; amendments 003, 004 |
| Both paid primaries are underpowered at central assumptions (H2 about 0.26-0.38, H3 about 0.19-0.29 at n 100-150) | REV-14 lines 437-445; option3 line 55 and section 2.3(b) |
| RC1 data are never a test set; RC1 values appear only as sensitivity rows; no RC1 contrast, effect size or sign is read | REV-14 lines 15, 58, 434-435; triggers lines 180-199; register line 43 |
| No second paid study (CS-3, CS-5, CS-6) beside this design | REV-14 line 653; option3 line 284; register line 558 |

## Findings

Count: **15 sentences** need change. 13 are out of date or conflict with the design. 2 more overclaim what the study
will show. Four of the 13 also overclaim (findings 1-4). Each finding gives the manuscript line, the problem, exact
replacement text and the source.

### A. The registered primary question "passes unchanged" to the 400 USD study (most serious)

The 400 USD study does not test the registered primary question (plans vs direct notes, models against each other,
at matched budget). It tests scope and locks (F2) and declared context (F1). The plan-vs-notes candidate (CS-3) is not
in it, and a second paid study is rejected. So "passes unchanged to the 400 USD study" tells the reader the later
study will answer that question. It will not.

**1. Status block, lines 9-12.** Out of date and overclaim.
- Current: "The registered primary question is not answered here; it passes unchanged to a later study of about 400
  run slots on a 400 USD cap (the "400 USD study"), which cites this report only as design rationale, never as
  evidence."
- Also out of date: "about 400 run slots". The study is staged. Its paid pilot has 48 cells. The full planning view
  has 548 paid cells (REV-14 line 473). If the triggers give Release, no main paid cell runs.
- Replacement: "The registered primary question is not answered here, and the later study planned under a 400 USD
  hard cap (the "400 USD study") does not take it up either: it asks narrower questions about scoped regeneration
  under locks and about declared context (Section 10.3). That study is staged: a paid pilot of up to 28 USD, then
  outcome-blind funding triggers decide whether its paid family runs. It cites this report only as design rationale,
  never as evidence."
- Sources: REV-14 lines 8-27; triggers lines 19-30; amendment 001 lines 9-10; option3 line 284; register line 558.

**2. Abstract, line 22.** Out of date and overclaim.
- Current: "The question passes unchanged to a later 400 USD study."
- Replacement: "The question stays open; the later 400 USD study asks narrower questions about scoped regeneration
  and declared context (Section 10.3)."
- Sources: as finding 1.

**3. Section 1, line 69.** Out of date and overclaim.
- Current: "The question passes, with its wording unchanged, to the later 400 USD study."
- Replacement: "The question stays open, with its wording unchanged. The later 400 USD study does not test it; it
  asks narrower questions about scoped regeneration under locks and about declared context (Section 10.3)."
- Sources: as finding 1.

**4. Section 7.1, lines 879-880.** Out of date and overclaim.
- Current: "The registered primary question stays unanswered here and passes unchanged to the later 400 USD study,
  which cites this report only as design rationale."
- Replacement: "The registered primary question stays unanswered here. The later 400 USD study does not test it
  (Section 10.3); that study cites this report only as design rationale."
- Sources: as finding 1.

**5. Section 7.1, line 875.** Overclaim.
- Current: "When those arms run, replay lets the engine stage be re-executed exactly ..."
- "Those arms" are plans vs notes, roles, tools and models. No funded or designed study runs them.
- Replacement: "If those arms are run in later work, replay lets the engine stage be re-executed exactly ..." (rest
  of the sentence unchanged).
- Sources: option3 line 284; register line 558; REV-14 line 653.

### B. Section 10 heading and 10.1-10.2 read as the 400 USD study's plan

**6. Section 10 heading, line 1109.** Out of date.
- Current: "## 10. What the 400 USD study should test"
- Under this heading, 10.1 and 10.2 list direct-notes, roles, tool and model arms. The chosen design runs none of
  them.
- Replacement heading: "## 10. Open tests and the planned 400 USD study"
- Add as the first sentence under the heading: "Sections 10.1 and 10.2 list tests this report could not run. The
  planned 400 USD study does not include them (Section 10.3); they stay open for later work under a separate
  approval."
- Sources: option3 line 284 ("Not worth it ... a second paid study (CS-3, CS-5, CS-6)"); register line 558; REV-14
  line 653 ("No second paid study is in this plan").

**7. Section 10.2, item 1, lines 1123-1124.** Conflicts.
- Current: "1. Run the blocked provider arms (direct notes, roles, tool-grounded diagnosis, model comparison) under an
  approved cap, with matched budgets, several runs per cell, pinned model versions and the product's repair limit."
- Replacement: "1. Outside the 400 USD study, which does not include them: run the blocked provider arms (direct
  notes, roles, tool-grounded diagnosis, model comparison) under a separately approved cap, with matched budgets,
  several runs per cell, pinned model versions and the product's repair limit."
- Sources: as finding 6.

### C. Section 10.3: the design is chosen, staged and partly decided

**8. Section 10.3 opening, lines 1135-1136.** Out of date.
- Current: "It lists the questions the 400 USD study may choose from, as kept in the candidate register
  (`candidate-studies.md`). Nothing in it is registered, approved or funded."
- The owner has approved the staged two-family design (O13), the triggers (O14), the 28 USD pilot cap and the F2
  primaries (O01). It is still not registered, and no main-block money is committed.
- Replacement (keep the first sentence "This subsection is untested hypothesis throughout." and the unit sentence
  that follows the replaced text):
  "The design is chosen but not registered, and no money is committed beyond a paid pilot of up to 28 USD. The owner
  approved a staged plan with two families on one sealed set of fresh briefs. F1 (CS-11) compares native basic
  regeneration (B) with the same generator given declared context (C), at 0 USD; its primary endpoint is chosen after
  a free nine-brief native pilot (A5). F2 (CS-1 with CS-2) is the paid family: scoped regeneration under locks (S)
  against whole-song regeneration (W) and against the same scoped request without locks (S-nolock). Its primary
  family is H2 (S vs W) and H3 (S vs S-nolock), both on the note edits needed to reach an acceptable export (E), Holm
  m = 2. Locked-material preservation (H1, S vs W) is a tested secondary. A paid planner arm D for F1 is held until
  A5. The study's arms B, C and D are not RC1's arms C and D. Funding is staged. A paid pilot runs on 10 development
  briefs. Six outcome-blind triggers (T1-T6), sealed before A5, then decide once, by arithmetic and before the
  withheld briefs are opened, between full F2, H2 alone and no F2, and whether D is added. They read cost, technical
  failure, within-arm noise, the lock-refusal rate, brief and engineering readiness, and A5's discordance share,
  never an arm contrast. T1 sets n: 100-150 briefs when F2 is funded. F1 keeps its full brief count in every
  outcome. The candidate register (`candidate-studies.md`) keeps the other questions below."
- Sources: REV-14 lines 17-35, 375-380, 406; triggers lines 19-30, 53-56, 64-164; amendments 001-002; register
  "O14 decided", "Pilot cap raised", "O01 decided".
- Note: the arm-name clash matters. The abstract (line 21) and Section 9 item 5 use "arm C" and "arm D" for RC1's role
  route and one-shot plans. The study's C and D are different arms.

**9. Table row CS-1, line 1142.** Out of date (question and status).
- Current question: "... does scoped regeneration keep the rest intact and need fewer edits to reach an acceptable
  export than regenerating the whole song?"
- Current status: "Primary in the REV-14 draft; protocol drafted, not registered; a paid family, added only if an
  outcome-blind trigger is met"
- Replacement question: "When a user asks to change one part of a song, does scoped regeneration under locks need
  fewer note edits to reach an acceptable export than regenerating the whole song (H2, primary), and does it keep
  locked material intact more often (H1, tested secondary)?"
- Replacement status: "Family F2 (paid). Primary H2 on E; protocol drafted, not registered; runs only if triggers
  T1, T2 and T5 hold after the paid pilot"
- Sources: REV-14 lines 29-35, 39-52; triggers lines 150-156.

**10. Table row CS-2, line 1143.** Out of date.
- Current status: "Candidate; nested in CS-1"
- Replacement status: "Family F2, primary H3 (S vs S-nolock on E); runs only if triggers T3 and T4 also hold, else
  "not run" and H2 is tested alone at two-sided α 0.025"
- Sources: REV-14 lines 30-34, 384-388; triggers lines 155-157, 169-171.

**11. Table row CS-11, line 1152.** Out of date.
- Current status: "Candidate; the working target; its primary costs 0 USD"
- Replacement status: "Family F1 (0 USD primary, exact McNemar, endpoint chosen after A5); paid arm D held until A5
  and added only if T6 and D's own pilot conditions hold"
- Sources: REV-14 lines 21, 375-377; triggers lines 136-164; amendments 003 and 004.

**12. Table rows CS-3, CS-5, CS-6, lines 1144, 1146, 1147.** Out of date (one finding for three rows).
- Current status: "Candidate; needs a direct-notes arm and its validator" (CS-3); "Candidate" (CS-5, CS-6).
- Replacement status, each row: "Not in the 400 USD study; a second paid study beside the chosen design is rejected
  (not affordable, needs its own engineering and brief set)". For CS-3 keep "; needs a direct-notes arm and its
  validator" after it.
- Sources: register line 558; option3 line 284; REV-14 line 653.

**13. Rejected designs, line 1158.** Out of date (incomplete).
- Current: "... an album study (about 45 USD per album pair, so 10 albums exceed the cap); and any confirmatory design
  under 60 briefs."
- Replacement: "... an album study (about 45 USD per album pair, so 10 albums exceed the cap); any confirmatory design
  under 60 briefs; n above 150; a second paid study beside the chosen design; and using any outcome of the study
  itself to decide whether to fund its paid family. The paid family is funded only at n of at least 100."
- Sources: register lines 557, 558, 562; triggers line 81.

**14. "What RC1 may inform", lines 1160-1161.** Conflicts.
- Current: "RC1 may inform feasibility, mechanics, cost per cell and variance, never which answer to expect. RC1
  effect estimates may inform conservative power sensitivity only."
- The sealed rule forbids reading any RC1 contrast, effect size, p value or sign for the funding decision. The
  protocol allows RC1 values such as refusal rates or variance only as labelled sensitivity rows. RC1 had no matched
  W or S-nolock arm, so it has no effect estimate for F2's contrasts.
- Replacement: "RC1 may inform feasibility and mechanics, never which answer to expect. RC1 cost per cell, refusal
  shares and within-arm test-retest may appear only as labelled sensitivity rows beside the funding triggers and the
  power tables. They never change a trigger verdict and never set n. No contrast between RC1 arms, effect size, p
  value or sign of an effect is read. RC1 had no matched W or S-nolock arm."
- Sources: triggers lines 85, 112, 180-199; REV-14 lines 58-59, 434-435; register line 43.

**15. Power sentence, lines 1161-1163.** Overclaim (by omission).
- Current: "For planning, a paired two-sided test at α = 0.025 with power 0.80 needs about 40 briefs for d_z 0.5 and
  about 111 for d_z 0.3."
- The figures are right (REV-14 table, lines 422-428). Alone, beside n of 100-150, they suggest the paid family is
  adequately powered. The protocol says it is not.
- Replacement: "For planning, a paired two-sided test at α = 0.025 with power 0.80 needs about 40 briefs for d_z 0.5
  and about 111 for d_z 0.3. Under the protocol's central assumptions, with ties and no-output cells, both paid
  primaries are underpowered at any n the cap allows: H2 about 0.26 at n = 100 and 0.38 at n = 150, H3 about 0.19
  and 0.29. A modest share of refused scoped plans can cancel or reverse H2. A null result will mean "not
  distinguishable at this n", never equivalence. The free F1 contrast is limited by how few briefs differ between
  arms, not by money (central power 0.35 at n = 100)."
- Sources: REV-14 lines 54-55, 437-447; option3 lines 55-56 and section 2.3(b); option3 line 280 ("What the money buys
  here is an oracle-counted replication ... not a likely significant result").

## Checked and consistent

- Section 9 item 20 (line 1103): "That RC1 data are a fresh test set for the 400 USD study. Data seen in RC1 are never
  reused as a holdout." Matches REV-14 lines 12, 15 and register line 43. No change.
- Line 1105 ("The "400 USD study" is the later study named in the abstract"): fine once finding 1 is applied.
- "Cites this report only as design rationale, never as evidence" (lines 11-12, 880): matches REV-14 line 15.
- Section 10.3 unit sentence (lines 1136-1138: brief as unit, realised notes, independent checker): matches REV-14
  sections 2 and 10.
- Rejected designs on pooling, RC1 p values, reused prompts, pseudo-replication, LLM judge, listening as primary:
  match register section 5.
- Section 7.2 and 7.3 make no claim about the 400 USD study beyond pointers to Section 10.1; those pointers stay
  valid after finding 6.

## Side note for the register (not a manuscript finding)

`candidate-studies.md` sections 4 and 8.2 still show the earlier option 3 figures (n = 150, planned 283, committed
363, "expected actual spend about half"). The T1 grid in option3-400-proposal.md supersedes them (n = 110 with D is
reachable only about 6% below planning prices; above f = 1.23 the outcome is Release). The manuscript does not quote
these figures, so nothing in it needs a change for this. The register's own section 10 and the "O01 decided" entry
already mark earlier text as superseded.
