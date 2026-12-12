# Red team: 400 USD study, exploratory design on research-written dev briefs

Date: 2026-12-09 (EST). Reviewer: independent research red team. Target:
[study400-exploratory-design.md](study400-exploratory-design.md) as committed at 2a87ec376 ("DESIGN"). No run output,
RC1 figure or study outcome was read. out/, the holdout, its backup and MidiGenesis-out were not opened or searched.
This file edits nothing else.

Sources checked: [study400-funding-triggers.md](study400-funding-triggers.md) at aa9786350 ("SEALED"); amendments
[001](study400-funding-triggers-amendment-001.md), [002](study400-funding-triggers-amendment-002.md) ("A002"),
[003](study400-funding-triggers-amendment-003.md) ("A003"), [004](study400-funding-triggers-amendment-004.md)
("A004"); [study400-brief-source-options.md](study400-brief-source-options.md) rev d ("OPT") sections 5A and 12, and
both red teams; [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) rev f ("REV-14");
h2-h3-power-check.md (research/paper:docs/lab/research-review-audit/h2-h3-power-check.md) ("POWER"); [study400-readiness.md](study400-readiness.md) ("READY");
[round8-amendments-study400.md](round8-amendments-study400.md) ("R8A"); [r14-audit-rules.md](r14-audit-rules.md);
[../paper/candidate-studies.md](../paper/candidate-studies.md) ("CAND"); [../paper/manuscript.md](../paper/manuscript.md)
("MS"). Line numbers are those of the files on research/paper at 2a87ec376.

Recomputation: standard-library Python run with `python -I` in the session scratchpad, not committed. `rt_t1e.py`
(exact fractions, the T1e table), `rt_width.py` (Newcombe method 10, normal-approximation E width, 400 replicates),
`rt_hl.py` (Hodges-Lehmann, 200 replicates, interval ranks by the normal approximation) and `rt_tie.py` (tie split).

## Counts

| Severity | Count |
|---|---|
| Blocker | 1 |
| Major | 9 |
| Minor | 14 |

What checks out:
- The T1e table (DESIGN:298-306) reproduces exactly from the stated model (m = 0.4f, d = (2/3)m, r = max(0.78, m),
  P = 38m + 10d). Every n, every "D added?" value and every ceiling matches. So do the f = 1.0 budget lines
  (DESIGN:310-318): 17.87 + 220.00 + 36.00 + 80.00 = 353.87, with K = 31.20.
- The Newcombe widths (DESIGN:102-109) reproduce within Monte Carlo error. Examples at n = 100: H2 central 0.204
  (stated 0.21), H3 central 0.189 (0.19), H2 high 0.252 (0.25), H3 low 0.081 (0.09).
- The mean-E normal widths (DESIGN:117-124) reproduce. Examples: H2 central 52.7 at n = 100 (stated 53), H3 high 61.1
  (63).
- Newcombe's method 10 (hybrid score, no continuity correction) is the right interval for a paired difference in
  proportions.
- The quotes in 005 items 4, 5 and 7 match A002:15-16, A003:13 and A003:16, and SEALED:169, word for word.
- Sealing 005 before A5 is lawful under SEALED:224-227 for a widening, with the owner's approval. That is the same
  path amendment 003 took.

## Blocker

### B1. Route (ii)'s default figure gives a smaller n than T1e, and 005 would lock that in

Evidence.
- DESIGN:446-447: "Default: X is the ceiling that T1e gives (P + n x B + R + 80, minus P)". So the default is
  X = n x B + R + 80.
- DESIGN:452-453: "With a smaller X, Room = X - 80 - R - K". With the default X this gives Room = n x B - K. K is
  never spent (DESIGN:317, "not spend"), but here it is taken out of a figure that never contained it.
- At f = 1.0 with D (the design's own planning row): default X = 353.87 - 17.87 = 336.00. Room = 336.00 - 80 - 36 -
  31.20 = 188.80. 188.80 / 2.20 = 85.8, so n = 80, not the 100 the table promises (DESIGN:302). Then the D rule
  (DESIGN:451, "n with D equals n without D or is at least 100") fails at 80. Without D the same X gives n = 100. So
  accepting the default changes both the arm set and n from what the record shows.
- 005 item 6 (DESIGN:421-424) binds route (ii) to "the arithmetic fixed in study400-exploratory-design.md at
  [sha256]". Once 005 is sealed, a fix that gives the larger n is a widening after A5. SEALED:226-227 and
  A004:18-19 forbid that, except through the owner's own section 7 deviation.

Effect. If 005 is sealed against this text, the owner's "accept the computed block" answer funds a smaller block than
the record shows, or the record must be corrected after A5 by a deviation.

Fix. Before 005 is sealed: define X as the spend cap beyond the pilot, and Room = X - 80 - R. Keep K as a separate
condition: P + X + K at most 390. Or set the default X = 390 - P, which reproduces T1e exactly. Add one worked line
at f = 1.0 that shows the default giving n = 100 with D.

## Major

### M1. T1e's arm set conflicts between 005, the design, OPT and the sealed rule

Evidence.
- SEALED:82-83: "T1 is always evaluated on S, W and S-nolock together, even when a later step drops S-nolock. It is
  not recomputed on a smaller arm set."
- 005 item 3 (DESIGN:411-412): "T1e is the sealed T1 formula with ... 60 ... in place of 100". By SEALED:82-83 that is
  a three-arm test.
- OPT Draft 2 (OPT:485): "T1e. n_fit as in sealed T1, on S, W and S-nolock. Met if n_fit is at least 60."
- DESIGN:285-289 defines T1e with "c_Snl if S-nolock is due" and "Met if such an n exists". DESIGN:228 only blocks
  the S and W block if T1e fails "with S-nolock (when S-nolock is due)". So when T3 or T4 fails, T1e is tested on S
  and W alone.
- Recomputed at f = 2.0 (m = 0.80, P = 28 by the cap): three-arm T1e has no n (Room 186.6, B 3.60). S and W alone
  give n = 80. So the design funds an S and W block that 005 item 3 and OPT Draft 2 would not.
- This departure is in neither 005 item 8 (DESIGN:431-434) nor section 13 (DESIGN:597-611). Section 13 lists five
  differences from OPT; this is a sixth, and it widens.

Fix. Name two values. "T1e" is the three-arm test, as 005 item 3 and OPT say. It decides the pilot stops and whether
a block can run. "n_e" is the size on the funded arms. If the S and W fallback is wanted, state it as a widening in
005 item 8 and section 13, citing SEALED:82-83. Also say which arm set the D-step guard uses under T1e (A004 item 5
fixed it to three arms for T1).

### M2. 005 item 4 is not "pilot only": it decides whether S-nolock and D can exist in the block

Evidence.
- DESIGN:427-429 (005 item 7): "Item 4 widens the pilot only ... It funds no main-block cell." DESIGN:466 (deviation
  row): "Widens the pilot stops only, within the 28 USD cap; funds no block."
- DESIGN:40-41 and 387-388 say why item 4 exists: without it "the block could only ever be S and W". So item 4's
  purpose and effect is to make T3 known and to give D its 10 pilot cells. Those are the inputs that let S-nolock and
  D into a later block (DESIGN:218-219, 450-451).
- A004 item 4 (A004:16-19) corrected the same kind of understatement in A003: "Amendment 003 does widen F2 against
  amendment 002, in one band only."
- Spend check (recomputed). Under the sealed T1 the cost stop fires when m is above about 0.496. Under T1e it fires
  only when m is above about 0.723 (390m <= 281.8 at the step-1 estimate, r = 0.78). In that band item 4 adds the
  8-cell retest and the 10 D cells: about 8.80 USD at m = 0.60, d = 0.40. The 28 USD cap still bounds the total, and
  above about m = 0.66 the cap cuts D cells first. So the "within 28 USD" part holds.

Fix. Reword item 7 and the deviation row. Item 4 widens pilot spend within the 28 USD cap, in the band m from about
0.50 to 0.72. In that band it makes T3 and D's pilot figures exist, so S-nolock and D become eligible for a block that
only route (i) or (ii) can fund. It funds no main-block cell by itself.

### M3. 005's list of departures is incomplete

Evidence. 005 item 8 (DESIGN:431-434) and section 7.5 (DESIGN:455) list SEALED:28, 29, 81, 161, 166-167, 178 and 208.
They leave out:
- SEALED:30: "The arm set and n follow from the triggers by arithmetic. Nobody chooses them by judgment." Route (ii)
  lets the owner name a smaller figure (DESIGN:504-505). That is a choice by judgment.
- SEALED:82-83, the three-arm rule (M1).
- SEALED:207: "The owner either accepts the outcome the table gives or releases the money." SEALED:208 is cited, but
  207 is the sentence that limits the owner to two answers.
- A002:16-17: "no change widens the funding outcomes". Item 4 departs from it (M2).
- A004 item 5 (A004:20-21): the guard "uses the three-arm T1". Item 4 swaps T1 for T1e but does not say whether this
  rule carries over.
- Amendment quotes have no line numbers. 005 cites SEALED by line but A002 and A003 only by quote.

Fix. Add these to item 8 (and to items 4 and 7 for A002 and A004). Give A002:15-17, A003:13-18 and A004:20-21 line
references beside the quotes.

### M4. "Planning prices" means two different things, and the owner question leans on the harsher one

Evidence.
- DESIGN:266-270 and DESIGN:40-41: "At planning prices (every S, W and S-nolock pilot cell charged 0.60 USD, so
  m = 0.60) the sealed T1 fails". That is f = 1.5.
- DESIGN:308: "at f = 1.0, the planning case", with m = 0.40 charged. There the sealed T1 holds at n = 120
  (DESIGN:302), the pilot runs to the end under amendment 002 and the guard, and 005 item 4 changes nothing.
- REV-14 has the same split: REV-14:532 "At planning prices (0.60 priced, so m = 0.40 charged)" against
  REV-14:608 "At planning prices exactly (0.60 charged), T1 fails" and REV-14:648 (pilot cells at 0.60 charged).
- Question 1, third option (DESIGN:530-532): "at planning prices the pilot stops early under the old rule, so any
  paid study you choose can only compare scoped and whole-song editing, without the lock test or arm D". This is
  true only if the real charge is about 0.50 to 0.72 USD per cell. At REV-14's priced planning figure it is false. The
  sentence overstates the cost of the option not recommended.
- Question 1, recommended option (DESIGN:525-526): "about 70-120 test cases" joins n = 70 (m = 0.60) and n = 120
  (m = 0.40) without saying they come from two price readings.

Fix. Use one term. Say "charged price per cell" with its value every time. In section 4.2, the summary and Question 1,
say: "005 item 4 matters only if the largest pilot charge is between about 0.50 and 0.72 USD per cell. Below that the
old rule already lets the pilot finish. Above it neither rule does." Rewrite the third option's cost to match.

### M5. The headline interval (BCa on the mean of E) is fragile for this endpoint, with no fallback

Evidence.
- DESIGN:65-66 makes the BCa interval on the mean paired E "the headline E estimate". E is zero for every tie. A
  failing cell costs N_scope (8-64), 2-32 for lock drift, or E_max = N_base + N_scope (208-864) (REV-14 section 4.2;
  POWER:21-22). So the mean is a sum of a few large, discrete values.
- At low discordance a sample has few non-zero differences: about 5 expected for H3 low at n = 100. The bootstrap
  distribution of the mean is then lumpy. BCa's acceleration comes from a jackknife that one E_max value dominates.
  Its coverage is not reliable in that range. The design's own table shows the problem: the H3 low width is 6 at
  n = 60 and 18 at n = 100 (DESIGN:122), which is not monotone. I reproduce it (6.4, then 17.2).
- REV-14:289 names Hodges-Lehmann as the "Main estimate" and the BCa mean as "Also". The design swaps them
  (DESIGN:65-73). Section 13 (DESIGN:597-611) does not list this change.

Fix. Pre-specify a rule now. For example: the BCa interval is reported only when at least 20 differences are non-zero.
Otherwise report the paired sign-flip (Fisher-Pitman) interval, or the percentile interval with a note. Or headline
the Newcombe share difference, which behaves well at every n in the table, and report the mean E second. State that
the mean E mostly measures the no-output share times song size. Add the HL-to-mean swap to section 13 as a change
from REV-14 section 5.

### M6. A main-block pause reads an outcome status per arm

Evidence.
- DESIGN:346-347: "If more than half of the cells of any arm in a block end `provider_error`, `uncertain` or
  `invalid_export`, the run pauses until a dated deviation entry."
- `invalid_export` is an outcome. It scores E = E_max (REV-14 section 4.2), and it is the arm's own failure to write
  a valid export, mostly W's. A pause on one arm's invalid-export share is a look at that arm's results.
- DESIGN:352 says "No interim look at P or E. The per-block checks read status codes and cost fields only." REV-14:695
  says "No interim efficacy or futility look at P or E." REV-14:684 has this stop for the pilot only.
- A deviation entry made to resume could change the route or templates mid-study, after one arm did badly.

Fix. Drop `invalid_export` from the main-block pause. Keep `provider_error` and `uncertain` (transport and billing).
If a pause on bad exports is wanted, pool it over all arms and state in advance that no template, prompt or route may
change at resume.

### M7. The scope-kind counts do not keep the 1.15 margin

Evidence.
- DESIGN:159-163: "at least 60 section, 60 region and 55 track briefs ... (175 in all)" and "At least 173 briefs pass
  inclusion at the freeze (150 x 1.15)". DESIGN:610-611 says these counts serve both O11 splits.
- At n = 150 under the continuity split (2/5, 2/5, 1/5) the block needs 60 section and 60 region briefs. A 1.15
  margin needs 69 of each. With 60, one P07 drop of a section or region brief cuts n to 140.
- Under equal thirds it needs 50 of each kind. A 1.15 margin needs 58. Track has 55.
- The margin is the redteam2 M9 fix (OPT 5A.1 item 7).

Fix. Write at least 69 section, 69 region and 58 track briefs (196 included), or keep 175 and say plainly that the
margin is 1.0 for section and region under the continuity split and 1.10 for track under thirds.

### M8. The paper text drops the limits the design says "the paper states"

Evidence.
- The design promises paper statements for the same-model-family risk (DESIGN:144-146, "The paper states this"), the
  order-grinding limit (DESIGN:198-199, "The paper states it"), the holdout-check gap (DESIGN:174-175) and the
  freeze date if the freeze slips (DESIGN:184-185).
- The replacement texts (DESIGN:550-586) contain none of these.
- DESIGN:560 calls research "an AI-assisted session". DESIGN:142-143 says it is "an AI agent session (Claude Code)".
  "AI-assisted" suggests a person writing with help. Every brief is written by an AI agent of the same family as the
  model under test.
- DESIGN:561: "freezes the list by its sha256 before the pilots". DESIGN:183-185 allows a freeze after A5 has run.
- Neither the design nor the paper text says that the brief writer has read RC1 results and knows the Round 8 plans.
  This research session wrote the RC1 report (MS) and hands findings to engineering. DESIGN:187 guards only one
  direction ("so engineering cannot fit Round 8 work to it"). OPT 5A.3 names the product, the tuning prompts and the
  templates, not RC1 outcomes.

Fix. Add to the 10.3 design paragraph, in plain words: every brief was written by an AI agent session of the same
model family as the model tested; that session had read RC1's results and knew the Round 8 changes; it could compute
the order seed before freezing; the briefs were not checked against the RC1 holdout prompts; the date of the freeze
against A5. Replace "AI-assisted" with "AI agent". Replace "before the pilots" with "before the paid pilot (before A5
if ready)". Add the RC1 and Round 8 exposure to DESIGN section 2.1 as a stated bias source of unknown direction.

### M9. Engineering: "the Round 8 hand-off needs no change beyond the MG-1109 hash check" is not true

Evidence.
- DESIGN:480 changes MG-1110: it drops HMAC keying and the `rc1_holdout` class, and adds "a per-brief report (flag
  code, value, matched source class and item)". READY:75 (E17) has MG-1110's acceptance as "counts only, never brief
  text". r14-audit-rules.md section 6.2-6.3 (lines 488-527) builds the record around keyed hashes and counts. A
  per-brief report that names the matched item adds output. It is not only narrower.
- READY:75 puts MG-1110 at "P05 (before sealing)". DESIGN:497-498 needs it passed before the list freeze, which should
  come before A5 (P03). That pulls a Round 8 feature forward by two stages. The design does not say who decides that
  or what happens if MG-1110 is late (in practice: the freeze slips past A5).
- R8A:264 (MG-1109 item 7) reads: "Funding link. T5 of the adopted funding note needs MG-1109 recorded pass". Under
  the design T5 is unknown and input (b) becomes a block condition (DESIGN:364). R8A needs that wording.
- DESIGN:42-43 says MG-1109 stays "as handed off". DESIGN:481 adds a pre-send check to it.
- DESIGN:486 puts the inclusion script "inside the kit verify step (MG-1045) ... engineering confirms at specify".
  No READY row owns it, and it now gates the freeze before A5.

Fix. Add a short hand-off list: MG-1110 fold (per-brief report, no HMAC, no holdout class, timing before A5, and an
E17 acceptance rewrite); MG-1109 fold (manifest hash check; the funding-link wording); an owner for the inclusion
script with a READY row. State the fallback if MG-1110 is not passed by A5.

## Minor

- m1. HL [0, 0] share (DESIGN:126). My check gives about 55% for H2 central at n = 60 (normal-approximation interval
  ranks), against the stated low end of 62%. Other low and central cells give 80-100%. High-case widths 7-15 match
  (H2 high 14.5 / 12.5 / 10.8; H3 high 11.0 / 8.0 / 7.0). Fix: name the interval-rank method (exact or normal) and
  say "about 55-100%", or quote the exact-rank figure.
- m2. Tie split (DESIGN:93-94: "moves the Newcombe width very little"). For H3 low at n = 100 the width is 0.085 at an
  even split and about 0.10 when 10% or 90% of ties are both-acceptable. That is about 18%. Fix: "a little, up to
  about 0.02 in the low cases".
- m3. DESIGN:294 says "d = 0.267f". The table's 357.05 (f = 1.10) needs d = (2/3) x 0.4f exactly. With 0.267f it is
  357.06. Fix: write "d = (2/3)m".
- m4. The H3 low row of the mean-E table (DESIGN:122) is a normal approximation on about 3-6 non-zero differences.
  Fix: print "not meaningful" there, rather than numbers.
- m5. "What RC1 may inform" (DESIGN:580-586) replaces only the middle sentences. The sentence before (MS:1208-1209,
  power 0.80 at alpha 0.025) and the one after (MS:1212-1213, F1 "central power 0.35 ... at alpha 0.05") stay, which
  is test language. "plus or minus 0.05 to 0.13 wide on each side" mixes half-width and width. "not distinguishable
  at this n" differs from section 1.2's "compatible with no difference and with differences up to". Fix: replace the
  whole paragraph and use section 1.2's wording.
- m6. CAND:753 starts D1 with "none compares, on fresh withheld briefs". Withdrawing D1 (c) (DESIGN:592) leaves that
  lead sentence wrong. Fix: reword the lead sentence too.
- m7. DESIGN:386-387: "Its items 1-3 are OPT's 005-e record note, unchanged in substance". OPT's 005-e item 3 is
  "Effect. This note changes no threshold ... and funds nothing" (OPT 5A.5). DESIGN's item 3 defines T1e. Fix: "items
  1-2 follow 005-e; item 3 is new".
- m8. Section 7.5 differs from OPT Draft 2 in ways section 13 does not list. The cap: "at most 390 minus" (DESIGN:446)
  against OPT's "400 minus". The reserve: "one retry ... or a price overrun" (DESIGN:456) against OPT's "replicates and
  in-flight stops". Fix: list both in section 13.
- m9. DESIGN:208-209 caps n at "the largest multiple of 10 that the included count of each scope kind supports". Under
  equal thirds, n = 100 or 110 cannot split evenly. No remainder rule is given. Fix: state one (for example, the
  extra briefs go to kinds in a fixed order).
- m10. DESIGN:85: the analysis set is briefs "with every funded arm complete". A brief missing only D (cap stop) then
  drops out of H2 and H3. Fix: complete pairs per contrast, or say why one set for all.
- m11. DESIGN:184 cites READY R06 for "before research reads any A5 output". READY:92 has R06's acceptance as "earlier
  than any fresh brief is opened", which the new design turns around. The readiness change list (DESIGN:489-492) does
  not mention R06 or E17's stage. Fix: add both.
- m12. Question 1 (DESIGN:518-532). "arm D", "repeat sample" and "the lock test" are not explained. The recommended
  option does not say that the smallest paid study drops from 100 to 60 test cases, that 005 loosens a sealed rule,
  or that the repeat sample and arm D add about 9 USD of pilot spend that is lost if no block is funded. Question 2's
  recommended option has no "Cost:" line (consent text, renders, a key holder). Fix: one plain line each.
- m13. DESIGN:69-70 keeps zeros for the HL interval. DESIGN:76 drops zeros for the Wilcoxon p value. The two can
  disagree on the same data. Fix: say so, or use Pratt for both.
- m14. MS:1201-1202 keeps "using any outcome of the study itself to decide whether to fund its paid family". Under
  route (ii) the owner chooses after seeing T3, a count of pilot briefs where two S samples differ on E = 0. That is a
  within-arm count, not a contrast, but the sentence should say so. Fix: add "beyond the within-arm noise count T3".

## Answers to the six focus questions, in one line each

1. 005: lawful before A5, but its departures list is incomplete (M3), item 4 is understated (M2), T1e's arm set
   conflicts (M1), and the route (ii) arithmetic it binds has an error (B1). It does not contradict OPT's
   route (i)/(ii) rule. It is a third kind of amendment (a pre-A5 pilot widening) and should say so.
2. Statistics: Newcombe method 10 and the widths are right. BCa on the mean of E needs a fallback (M5). The HL claim
   is plausible (m1). One stop rule looks at an outcome (M6). No "significant" or Holm language is left in the
   design. Some test language is left in the paper paragraph (m5).
3. Budget: the T1e table and the 353.87 ceiling reproduce exactly. The default X in 7.5 does not (B1).
4. Honesty: the same-family risk and the order-grinding limit are stated in the design but not in the paper text.
   RC1 and Round 8 exposure is stated nowhere (M8).
5. Engineering: not consistent with R8A and READY on MG-1110, the MG-1109 funding link and the inclusion script (M9).
6. Owner questions: they stand alone in form, but the cost of the third option is overstated under one price reading
   (M4), and some costs of the recommended option are missing (m12).
