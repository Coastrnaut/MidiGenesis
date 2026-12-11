# Red team: option 3 at 400 USD (option3-400-proposal.md, f0037281d)

Status: independent research review, 2026-12-09. Reviewed before the proposal goes to the owner as a 400 USD spending
decision. It registers nothing and spends nothing. No run output was read. out/, the holdout, its backup and
MidiGenesis-out were not opened or searched.

Sources read: the proposal at f0037281d; rev14-candidate-studies.md (planning prices, section 0); the protocol draft
rev14-new-study-protocol-draft.md at the proposal's pin aa06b19fc and at the later 03e08ce71; r05-design-memo.md;
r08-novelty-prep.md; s9-s11-protocol-clauses.md; design-gap-routes.md (sections 1-5 at f0037281d, section 6 added at
d00a009aa); study400-readiness.md; ../paper/v2/rp031-stage1-commands.md and ../paper/v2/rp031-report.md; the cap
code comments in tests/tools/real_validation.cpp (lines 30-45, 405-440, 4765-4805).

Note on pins: the proposal's ten pins all exist and name the right files. But two inputs changed after it was
written: the protocol draft (03e08ce71: one no-output rule, W gets the base plan) and design-gap-routes.md
(d00a009aa: route C for W). Several findings below come from those changes.

## Summary by severity

| Id | Severity | Finding |
|---|---|---|
| RT-01 | blocker | The endpoint change (P out of the primaries, H3 in) is bundled into a spending question, contradicts a binding owner decision, rests on a stale ceiling argument and costs H2 power |
| RT-02 | major | S and S-nolock are priced at half of W, but the route spec makes their output as large as W's. At consistent prices n = 150 does not fit; about 110 does |
| RT-03 | major | The H3 power model (binary, 80/20 toward S) ignores S refusals scored as no output, and the 80/20 split is not justified. At 70/30, n = 150 gives power 0.43 |
| RT-04 | major | The cap-stop explanation is wrong about what the 37 USD margin does, and the code does not yet enforce a 400 USD study cap |
| RT-05 | major | F1 secondary D vs S confounds context with reply kind and generator |
| RT-06 | major | 195 sealed briefs from unpaid volunteers, with no named custodian and no calendar, all written before n is known |
| RT-07 | major | The paid critical path is understated: the S, W and S-nolock routes do not exist yet, MG-1109's dependencies are wrong, and the "not committed" note is stale |
| RT-08 | minor | Multiplicity: state the study-wide bound; the shared S arm; a Holm member with no test |
| RT-09 | minor | The final-n rule silently leaves REV-14's worst-case basis; a mid-run cap stop can leave fewer than 60 briefs |
| RT-10 | minor | McNemar power is used for a Wilcoxon test on E |
| RT-11 | minor | "Main-block calls 390 to 700" mislabels totals of paid cells |
| RT-12 | minor | Master 7.3's fair-baseline rule is not addressed for W |
| RT-13 | minor | F1's n ("the full brief count") is not defined |
| RT-14 | minor | S9-6 (g) lists the repair limit for S, W, S-nolock and Q, not D |
| RT-15 | minor | D's price (S plus one third) has no stated basis |
| RT-16 | minor | The F2 pilot stop differs from REV-14 section 14 without saying so |

What checks out is listed in section 3.

## 1. Findings

### RT-01 (blocker). The endpoint change is bundled, contradicts a binding decision and rests on a stale argument

Evidence:
- The protocol's binding owner decisions (2026-12-09) say the primary endpoint "measures locked-material
  preservation and the edits needed" (rev14-new-study-protocol-draft.md, lines 8-11). Proposal section 2.4 moves P
  (H1) out of the primary family. Section 5, option 1, puts this inside the split choice. Option 2 is the only
  option that keeps REV-14's primaries. So the owner cannot choose n = 150 with D without also dropping P.
- O01 offers two answers: P and E as co-primaries, or E alone (study400-readiness.md, O01). The proposal offers a
  third (E and H3) and says it "answers O01 and O05 together". R05 recommended dropping S-nolock (r05 section 7 item
  4). The proposal does not say it reverses R05 on this point.
- The reason given, "P under S is near 1 by construction", no longer holds. At 03e08ce71 the protocol scores every
  no-output cell, including an S lock refusal, as P = 0 and E = E_max (sections 4.1, 4.2, 11). P under S is then
  below 1 by the refusal share. SeraEdit, the closest prior work, reports 34/110 wrong refusals (r08 section 3.1).
  So H1 now carries a real question: what S's refusals cost.
- Holm cost to H2. In REV-14, H1 is very likely to reject at step 1, so H2 is in practice tested at 0.05. If H3
  (likely small, by the proposal's own words) replaces H1, H2 is mostly tested at 0.025. Normal approximation,
  efficiency 0.955 (my script): at d_z 0.3, H2 power is 0.83 at 0.05 and 0.76 at 0.025 for n = 100. At n = 150 it is
  0.95 and 0.91. The proposal does not mention this cost.
- It was decided before any data. This is not choosing an endpoint from results. But the stated reason is power for
  H3, and the endpoint was changed in the same document that sizes the study. A reviewer will see that.

Fix: take the endpoint question out of the split question. Ask the split under REV-14's primaries (H1 and H2) as the
default. Ask separately, as O01 with a third option, whether H3 replaces H1. State that this reverses R05 on
S-nolock and conflicts with the binding text. Show the H2 Holm cost. Redo the H1 rationale under the 03e08ce71
no-output rule.

### RT-02 (major). S and S-nolock are under-priced against the route spec

Evidence:
- The planning prices are S = S-nolock = 0.30 and W = 0.60, "W writes the whole song, so assume twice S" (protocol
  section 13; register section 0).
- The route spec recommends `reply` = `revised_plan` for S and S-nolock: the model returns the complete revised MGL
  plan (design-gap-routes.md 2.2). S's request also carries `base_plan` and the MG-453 scope payload with per-note
  lock flags (2.1). Section 6.5 says: "under `revised_plan` both S and W return a full plan, so the output size is
  similar. W's input is a little smaller." So S and S-nolock cost about as much as W, or more.
- At consistent planning prices (S = S-nolock = W = 0.60, D = 0.40, replicates 30 x 1.20 = 36), the final-n rule
  gives 2.20 n + 36 <= 294, so n = 110, not 150. At 1.5x this gives n = 70. At 2.0x it gives fewer than 60, so D is
  dropped. Without D at 2.0x, 3.60 n + 72 <= 294 gives n = 60.
- "Actual spend is likely about half of planned" holds only for W, which has an RC1 analogue (arm A, 0.164776). S, S-nolock and D
  have "no RC1 measure" (proposal 1.1). The claim is not supported for 3 of the 4 paid arms.

Fix: price S and S-nolock at W's price (0.60), or give a reason why not. Redo the split table, the final-n table and
options 1-3. Tell the owner the likely n is about 100-110 at planning prices, and that 150 needs prices below plan.
Size authoring to that (see RT-06).

### RT-03 (major). H3's power model does not fit H3

Evidence:
- My recomputation of the proposal's table matches it to two decimals (section 2). But the table assumes an 80/20
  split of discordant briefs in the expected direction. Nothing justifies 80/20. Power is very sensitive to it:

| n | alpha 0.025, d = 0.20, split 0.80 | split 0.75 | split 0.70 |
|---|---|---|---|
| 100 | 0.63 | 0.43 | 0.25 |
| 150 | 0.85 | 0.66 | 0.43 |

  At a 70/30 split, power 0.80 needs n = 310 at d = 0.20 (alpha 0.025) and 260 at alpha 0.05.
- For H3 the sign is not clear. S-nolock never gets a lock refusal. S does, and under the no-output rule a refused
  S cell scores E = E_max = N_base + N_scope (protocol 4.2 at 03e08ce71). Under the proposal's own pin (aa06b19fc)
  a refused S cell kept the base and scored E = N_scope (design-gap-routes.md test 3.4-5). Either way, an S-nolock
  plan that drifts a little into locked material can score lower E than a refused S. Discordant pairs may favour
  S-nolock. The proposal's picture ("most pairs tie") covers only the case where the model never touches locked
  material.

Fix: model H3 with three cell types (both tie; S refused; S-nolock drifts) and two-sided splits from 50/50 to 80/20.
Report the power at 70/30 and 75/25 beside 80/20. State that H3 can reject in the "wrong" direction. If H3 stays a
primary, say what a significant S-nolock advantage would mean.

### RT-04 (major). The cap-stop rule is safe for a different reason than stated, and the code is not ready

Evidence:
- Proposal 1.1 says a block of 40 cells "holds about 31 USD in flight" and "the 37 USD margin covers one block". But
  9.351000 USD was step 0's dry-run total worst case for 12 cells (rp031-stage1-commands.md, step 0), not money in
  flight at one time. The guard reserves one request's worst case before each send (real_validation.cpp:413-420:
  committed + inflight + worst > cap refuses). Reservations count inside the 390 run cap, so they never use the
  37 USD margin. Only 10 USD lies between the run cap and 400.
- What actually keeps spend under 400: the request guard checks spent plus reserved before every send, under a
  cross-process lock (real_validation.cpp:33-34), and each reservation is at least the actual charge (input upper
  bound times max(input, cache-write) price, plus max_tokens times output price; lines 414-416). The guarantee
  fails only if the price table is wrong, or if spend happens outside the guard.
- Today's code is not a 400 USD study cap. It hard-codes a combined cap of 1000 USD, shares of 500 and 400, a stop
  on 2026-12-12 23:59 EST, and an opening balance outside the cap (lines 36-40). `--cap` is clamped to the share.
  The proposal's row for MG-1078 and MG-1079 says "None" for changes.
- Key rollover. The ring cap is cumulative across keys (lines 37-41), so rollover does not reset it. But the
  proposal does not say that the study's keys are fresh and used only for the study, or that the provider console
  limits are set as a second guard.
- Replicates. The cap-stop rule runs "blocks of 10 briefs". The replicate block (60 cells) is not said to run in
  blocks. At 2.0x, its worst case at 0.78 x 2 per cell is about 94 USD. Once more than about 40 USD of the reserve
  is used, it would not fit as one block.

Fix: rewrite 1.1 and 1.4. Say the protection is the per-request guard plus reservation at or above the charge. The
37 USD is slack against a wrong price table, not in-flight money. Add an MG-1079 acceptance item: a study ring with
a 400 USD cap counted over every key and process, no opening balance outside it, the study's own deadline, a
dry-run proof that `--cap 390` refuses. Require dedicated study keys with provider console limits that sum to at
most 400. Run replicates in blocks of 10 under the same start rule.

### RT-05 (major). D vs S confounds context with reply kind and generator

Evidence:
- The route spec gives D `reply` = `transaction`, run through MG-159 and MG-1059 (the native generator). It gives S
  `reply` = `revised_plan`, compiled through the plan path (design-gap-routes.md 2.2, 3.1). So D differs from S in
  three ways: declared context, reply kind and the generator that writes the notes.
- The proposal calls D "S request plus declared context" (1.1, 4) and tests D vs S in F1's secondary family (3).
  A difference cannot be put down to context.
- D vs C is the clean pair: same generator, same locks, same context bytes (design-gap-routes.md 3.1). They differ
  only in who plans the scope.

Fix: keep D vs C as F1's confirmatory secondary (Holm m = 1, or m = 2 with another clean pair). Report D vs S as
exploratory. Or, if D vs S must stay, give D the `revised_plan` reply and say that D vs C then differs in generator.

### RT-06 (major). The brief workload is large, unscheduled and fixed before n is known

Evidence:
- 195 briefs at 15-20 minutes is 49-65 hours of unpaid volunteer time (proposal 3). The owner ruled out participant
  payments (protocol, binding decisions). No author or custodian is named: O03 is open and has the longest lead
  time (study400-readiness.md, section 3 and O03).
- The set must be sealed before P06. The final n is set after the paid pilot, after P08. So all 195 are written even
  if n ends at 70 (2.0x) or about 110 (RT-02).
- More exclusions than REV-14 assumed. D needs a non-empty declared context: a brief with no neighbour fails before
  any send (design-gap-routes.md test 3.4-10). The 16-note lock-set floor is computed from the realised base, which
  authors do not see. The 30% spare (130 per 100) may be too small, and the context rule may change the sampling
  frame for F2 (no scopes at the song's start or end).
- The proposal gives no dates. Custodian time (10 h) covers template checks only, not the overlap audit
  replacements, sealing or the open.

Fix: target about 130-145 written briefs (n about 100-110, per RT-02). Name the custodian before the owner commits.
Put the context inclusion rule in the shared inclusion list now, for both families, and count it in the spare.
Add a dated schedule from O03 to sealing. Or seal in two tranches, both before P06, with the second used only if the
final-n rule needs it.

### RT-07 (major). The paid critical path is understated, and parts of the proposal are stale

Evidence:
- No paid route for S, W or S-nolock exists today, and no Round 8 row names one (design-gap-routes.md section 1).
  The route spec puts the shared builder at about 4 h, route B at about 4 h more, W at about 5.5 h, and D at about
  7.5 h beyond the builder (11.5 h in all). That is about 21 h of paid-path engineering. It starts only at X06 (section 5 item 4). Proposal 3 says
  only the brief count and MG-1061/MG-1062 are added to the path.
- The proposal says "`design-gap-routes.md` is not committed on any branch yet". It was committed in the same commit
  (f0037281d).
- The W template gap was open at f0037281d (design-gap-routes.md 4.5: "still a separate gap"). It was closed after
  the proposal, at d00a009aa (section 6). That section also requires W to carry the base plan. The proposal's W
  price and its MG-1109 row should be updated to match.
- MG-1109's dependencies list MG-1059, but S, W and S-nolock do not use scoped regeneration (design-gap-routes.md
  4.6, 6.8). They omit MG-1081 (`mg_real_run`, the only place the routes may run) and MG-1080 (leak scan of
  `base_plan`).
- W stays one route family with S only if O02 picks the one-shot route. If O02 picks `aisong`, W's planning price is
  3.20 per cell (register section 0), and the split fails. The proposal does not mention O02.

Fix: add the route work to the schedule in section 3. Remove the stale sentence. Correct MG-1109's dependencies
(MG-1043, MG-1044, MG-1078, MG-1079, MG-1080, MG-1081). State that the split assumes O02 = one-shot, and that `aisong`
voids it.

### RT-08 (minor). Multiplicity

Evidence: each family's Holm is valid under any dependence, so the shared briefs do not break it. But with no
correction across families, the chance of at least one false primary claim in the study is up to 0.10 (Bonferroni
bound, any dependence). F1's secondary uses S, which is also an F2 arm, so one bad S sample moves both families. F2's
secondary family keeps "cost per acceptable export (no test claim)" as a member of a Holm family of 4, which leaves
its m undefined. The alpha 0.025 column is Holm's first step only, so it is a lower bound on power.

Fix: state the study-wide 0.10 bound and that each claim is per family. Name S as shared. Take the cost estimate out
of the Holm family (m = 3), or give it a test. Label the 0.025 column "Holm step 1, lower bound".

### RT-09 (minor). Final-n basis and mid-run cap stops

Evidence: REV-14 sets n by the dry-run worst case per cell. The proposal sets it by price factors on planning prices.
Safety is still kept by the block start rule, so this is allowed (R09: "or runs in blocks that each fit"). But the
proposal does not say it changes the rule. If prices rise during the run, blocks are cut as "not run (cap)". Nothing
says what happens if fewer than 60 complete briefs remain, or how the replicate subset is redrawn.

Fix: state the change of basis. Add: if a cap stop leaves fewer than 60 complete briefs, F2 is reported as
exploratory. Draw replicates only from completed briefs, by the registered generator.

### RT-10 (minor). McNemar power used for a Wilcoxon test

Evidence: H3 is a Wilcoxon test on E (proposal 2.4). Section 2.3 reads its power from the McNemar table. That is a
sign-test approximation. It holds only if the size of the E differences carries no information.

Fix: label it as an approximation, or simulate the Wilcoxon on a stated E distribution with ties and E_max cells.

### RT-11 (minor). Cell counts mislabelled

Evidence: "Main-block calls rise from 390 (REV-14) to 700 paid cells". 390 and 700 are total planned paid cells,
pilot and replicates included (protocol 13; proposal 1.2). Calls are more than cells, since a cell can have a repair.

Fix: "planned paid cells rise from 390 to 700; calls are at most 2 per cell".

### RT-12 (minor). Fair-baseline rule

Evidence: master 7.3 warns against a weakened baseline, and R05 kept W only as a technical control for that reason
(r05 sections 6-7). Option 3 makes W a primary competitor again. W now carries the base plan (protocol 3 at
03e08ce71), which answers most of the concern, but the proposal does not say so.

Fix: one sentence: W gets the base plan and the same request bytes minus `scope`, checked by record
(design-gap-routes.md 6.2).

### RT-13 (minor). F1's n is not defined

Evidence: "F1's native primary keeps the full brief count whatever the paid n is." It could mean 150, or every
included brief (up to about 195 less exclusions).

Fix: fix F1's n now, before sealing: for example every included brief, in seeded order.

### RT-14 (minor). D's repair limit

Evidence: S9-6 (g) says "At most 1 repair per cell (S, W, S-nolock and the Q arms)". D has 1 repair by the
proposal (1.1) and the route spec (3.1), but no rule lists it.

Fix: add D to S9-6 (g) at P06.

### RT-15 (minor). D's planning price

Evidence: 0.40 is "S plus one third for context input tokens", set by the proposal itself. D's reply is a
transaction (smaller output), but its input holds the base plan, the scope payload and the context. No RC1 measure
exists.

Fix: label 0.40 as an assumption, and show D at 0.60 as a sensitivity row.

### RT-16 (minor). Pilot stop wording

Evidence: REV-14 section 14: if more than half the pilot cells fail in any arm, "stop and fix by a dated amendment
before the withheld set is opened". The proposal: the pilot "stops F2". These are not the same.

Fix: use REV-14's wording, and add the D-only branch after it.

## 2. Recomputed numbers

Arithmetic (all match the proposal):
- Pilot 10 x (0.30 + 0.60 + 0.30 + 0.40) = 16. Main 150 x 1.20 = 180. D 150 x 0.40 = 60. Replicates 30 x 0.90 = 27.
  Planned 283. Cells 40 + 450 + 150 + 60 = 700. Committed 283 + 80 = 363. Margin 400 - 363 = 37 (but only 27 below
  the 390 run cap; see RT-04).
- Final-n budget 390 - 80 - 16 = 294. 1.0x: 1.60 n + 27 <= 294, n <= 166, so 150 (ceiling). 1.5x: 2.40 n + 40.5,
  n <= 105, so 100. 2.0x: 3.20 n + 54, n <= 75, so 70. D is dropped above about 2.39x.
- Option 2: 16 + 120 + 40 + 27 = 203, committed 283, 117 left. Option 3: 12 + 180 + 27 = 219, committed 299.
- RC1: 9.351000 / 12 = 0.779 per cell; 0.78 / 0.164776 = 4.7x; 0.60 / 0.164776 = 3.6x; 40 x 0.78 = 31.2.
- Authoring: 195 x 15-20 min = 49-65 h; 130 x 15-20 min = 33-43 h; custodian 195 x 3 min = 9.75 h, 130 x 3 = 6.5 h.
- SeraEdit figures (72/110, 63/110, 34/110) match r08 section 3.1.

Exact McNemar (scratch script, `python -I`, standard library only, no repo import; kept in the session scratchpad,
not committed). Two-sided p = min(1, 2 P(X <= min(b, c))), X ~ Bin(m, 0.5).
- Checks: b = 6, c = 0: 0.03125; b = 5, c = 0: 0.0625; b = 7, c = 0: 0.015625; b = 8, c = 1: 0.0390625;
  b = c = 5: 1. Critical b at 0.05: 9/10, 15/20, 21/30; at 0.025: 9/10, 16/20, 22/30. All match.
- Power, split 0.80 (a = alpha):

| n | a 0.05, d 0.10 | d 0.20 | d 0.30 | a 0.025, d 0.10 | d 0.20 | d 0.30 |
|---|---|---|---|---|---|---|
| 60 | 0.151 | 0.455 | 0.685 | 0.084 | 0.356 | 0.569 |
| 80 | 0.261 | 0.617 | 0.821 | 0.174 | 0.504 | 0.737 |
| 100 | 0.362 | 0.736 | 0.904 | 0.267 | 0.628 | 0.854 |
| 120 | 0.454 | 0.819 | 0.953 | 0.354 | 0.735 | 0.921 |
| 150 | 0.578 | 0.903 | 0.985 | 0.469 | 0.852 | 0.970 |

  This matches the proposal's table after rounding. Smallest n (step 10) for power 0.80: 240, 120, 80 at 0.05 and
  280, 140, 90 at 0.025. These match too.
- Sensitivity the proposal lacks (split 0.70): n = 150 gives 0.256, 0.525, 0.738 at 0.05 and 0.175, 0.426, 0.635 at
  0.025. For power 0.80: 520, 260, 180 at 0.05 and 620, 310, 210 at 0.025.
- Wilcoxon (normal approximation, efficiency 0.955, alpha 0.025): d_z 0.2: 0.23, 0.39, 0.46, 0.56 at n 60, 100, 120,
  150; d_z 0.3: 0.51, 0.76, 0.83, 0.91; d_z 0.4: 0.78, 0.95, 0.98, 0.99. MDE 0.315 at n = 100 and 0.258 at n = 150.
  All match.

## 3. What checks out

- Every pin exists and names the right file.
- All split, committed, option and final-n arithmetic.
- The McNemar rule, the goldens, the critical values and the whole power table at 80/20.
- The Wilcoxon table and the MDEs.
- The RC1 cost figures (0.164776, 9.351000 for 12 cells) and the reading that W's planning price is 3.6x RC1's
  largest arm A cell.
- No resend of uncertain requests, the reserve's limited uses, and owner activation at P08 (O17) are kept.
- The R08 reading: SeraEdit already covers S vs W; the lock ablation, the oracle-counted endpoint and the D step are
  the narrower new parts.
