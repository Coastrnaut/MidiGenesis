# Funding triggers for the paid family of the 400 USD study (pre-registration note)

Owner approval, relayed verbatim by the PM on 2026-12-09: "Approve both (Recommended)". As relayed, it adopts T1–T6
as written and approves a pilot cap of up to 20 USD from the 400 USD study (section 8).

**ADOPTED 2026-12-09 (owner via PM, verbatim quote above); sealed by its commit before A5.**

Date: 2026-12-09 (EST). Author: research lead. The note registers nothing and funds no main-block cell. No run output
was read to write it. No RC1, RP-031 or stage-2 figure was read.

Sources: [discordance-yield.md](discordance-yield.md) at 4af3bc467 (sections 6 and 7);
[../paper/candidate-studies.md](../paper/candidate-studies.md) section 10 (staged plan and the allowed-input list);
[option3-400-proposal.md](option3-400-proposal.md) (split, final-n rule, cap-stop rule, pilot stops);
[rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) (sections 4.2, 7, 13, 14).

Where this note and a source differ, this note is the rule for the funding decision. It changes no endpoint, test
or analysis of the study itself.

## 1. What the rule decides

- **F1** (native B vs C) costs 0 USD. It is not decided here. It keeps its full brief count in every outcome.
- **F2** is the paid family: arms S, W and S-nolock, with the replicate block (a second S and W sample on 30
  briefs) and the 80 USD reserve.
- **Arm D** is the paid secondary of F1. It is decided here too, because it spends held money.
- The rule has four possible outcomes, and only four:
  1. **Full F2**: S, W and S-nolock; primary family H2 and H3.
  2. **H2 alone**: S and W; S-nolock is not run; H3 is reported as "not run".
  3. **Release**: no F2 arm runs; all held money is released; F2 is reported as "not run".
  4. Arm D is added to outcome 1 or 2, or not, by its own condition (section 5). D never runs under outcome 3.
- The arm set and n follow from the triggers by arithmetic. Nobody chooses them by judgment.

## 2. Order of events

1. This note is sealed by its commit (section 9).
2. The free A5 pilot runs (nine dev briefs, native, 0 USD). T6 is recorded.
3. Registration, P06, P07 and the owner's budget activation at P08 (O17).
4. After X06 (the pilot needs the scoped request builder), the paid pilot runs on 10 research-written dev briefs,
   plus a second S sample on the same 10 briefs, within the 20 USD pilot cap.
5. T1–T5 are computed and recorded.
6. **The decision moment** (section 7).
7. Only then is the withheld brief set opened, and only then may a main-block paid call be made.

If a step does not happen, the triggers that depend on it are unknown (section 3).

## 3. General rules

- **Unknown counts as not met.** A trigger is unknown when its input record does not exist at the decision moment,
  when a named field is missing, or when its denominator is below the minimum stated for it. An unknown trigger is
  treated exactly like a failed one.
- **Ties.** "At most" and "at least" include the threshold value. Shares are computed as exact fractions and are
  not rounded before the comparison.
- **Dev material only.** Every trigger reads dev briefs, pilot records, ledger records or the custodian's
  certificate. None reads the withheld set.
- **No arm contrast on an outcome.** No trigger compares two arms on P, E, D_lock, a scope check, a continuity
  measure or a preference. T3 and T4 read one arm at a time.
- **Pilot records only from the registered pilot.** A cell run outside the registered paid pilot is not an input.

## 4. The triggers

The attempt record is the per-attempt row of REV-14 section 7 (fields: attempt id, brief, arm, replicate, status,
reserved USD, charged USD, and the S9-5 fidelity fields). "Pilot cell" means the scored attempt of one arm on one
pilot brief: the first attempt that reached a response, or the end state if none did.

### T1 – Cost fits

- **Input fields.** From the paid pilot's attempt records: `charged USD` and `reserved USD` of every pilot cell of S,
  W and S-nolock (and D, for section 5), and the total charged USD of the pilot including the second S sample.
- **Who and when.** Research computes it after the paid pilot closes and spend is reconciled. The PM re-checks the
  arithmetic.
- **Formula.**
  - For each arm a: c_a = 1.5 x the largest charged USD among that arm's 10 pilot cells. Refused and failed cells
    count at their charged cost.
  - r_a = the largest reserved USD among that arm's pilot cells (the request guard's in-flight reservation, not
    scaled).
  - Per brief: B = c_S + c_W + c_Snl.
  - Replicates: R = 30 x (c_S + c_W).
  - One block in flight: K = 10 x (r_S + r_W + r_Snl).
  - Pilot spend: P = the pilot's actual total charged USD.
  - Room = 390 - 80 - P - R - K.
  - n_fit = the largest multiple of 10 in [60, 150] with n_fit x B <= Room. If no such value exists, n_fit is none.
- **Threshold.** Met if n_fit is at least 100.
- **Arm set.** T1 is always evaluated on S, W and S-nolock together, even when a later step drops S-nolock. It is
  not recomputed on a smaller arm set.
- **Unknown.** Any of the three arms has fewer than 8 pilot cells with a charged USD value, or P is not reconciled.
- **Sensitivity only.** RC1 cost per cell (section 6) is reported beside T1. It never changes T1.

### T2 – Technical validity

- **Input fields.** `status` and the S9-5 fidelity result of every pilot cell, from the paid pilot's attempt records
  (including the second S sample and D).
- **Who and when.** Research, after the paid pilot closes. The PM re-checks.
- **Formula.** For each of S, W and S-nolock: f_a = (pilot cells with status `provider_error`, `uncertain` or
  `invalid_export`, or with a fidelity failure such as `field_missing`) / (pilot cells of that arm). A lock refusal
  (`refused`) is not a technical failure.
- **Threshold.** Met if f_a is at most 0.20 for each of S, W and S-nolock (at most 2 of 10), **and** no pilot attempt
  in any paid arm (S, W, S-nolock, D, second S sample) has status `uncertain`.
- **D.** D's own failure share is not part of T2. It is part of D's condition (section 5).
- **Unknown.** Any of the three arms has fewer than 8 pilot cells with a status.

### T3 – Within-arm noise is bounded

- **Input fields.** For the 10 paid-pilot dev briefs: the acceptable-export indicator of the first S sample (S1)
  and of the second S sample (S2). Acceptable export is E = 0 as defined in REV-14 section 4.2, scored by the
  MG-1102 oracle. Under the uniform no-output rule a refused, failed or missing S cell is not acceptable.
- **Who and when.** The engineering lead runs the scoring after the paid pilot closes. The script reports exactly
  two numbers: the count of discordant briefs and n_pairs. No per-brief value and no count of acceptable exports in
  either sample is shown to research, the PM or the owner, or written into the decision record.
- **Formula.** d_SS = (briefs where the S1 indicator differs from the S2 indicator) / n_pairs. n_pairs = pilot
  briefs where both S1 and S2 have a scored end state.
- **Threshold.** Met if d_SS is at most 0.25. At n_pairs = 10 this is at most 2 discordant briefs.
- **Unknown.** n_pairs below 8, or the second S sample was not run.
- **Sensitivity only.** RC1 within-arm test-retest (section 6) is reported beside T3. It never changes T3.

### T4 – Lock mechanism is present (for H3)

- **Input fields.** For each first-sample S pilot cell: `status` and the refusal code the workspace returned with
  the attempt.
- **Who and when.** Research, after the paid pilot closes. The PM re-checks.
- **Formula.** t_lock = (S1 cells whose first attempt was refused with `ws.service.locked`) / (S1 cells whose first
  attempt reached a response). A repair attempt is not counted. The second S sample is not counted.
- **Threshold.** Met if t_lock is at least 0.10 (at least 1 of 10).
- **Unknown.** Fewer than 8 S1 cells reached a response, or the refusal code is not recorded with the attempt.

### T5 – Briefs and engineering exist

- **Input fields.** (a) The custodian's sealing certificate: count of sealed, certified included briefs N_sealed and
  the sealed-set hash. (b) The ledger in force (main's `.autonomy/ledger.json`, or the round8/integ pending ledger
  before X06): pass records for MG-1078, MG-1079 and the paid-route id for S, W and S-nolock (proposed MG-1109; the
  id the lead allocated is named in the decision record). (c) The qualified release SHA (P07) named in those
  records.
- **Who and when.** The PM, at the decision moment.
- **Threshold.** Met if N_sealed is at least 130 and all three ids are recorded pass on the qualified release.
- **Unknown.** No certificate, or a missing pass record, or a pass on a SHA other than the qualified release.
- **Cap on n.** Final n never exceeds the largest multiple of 10 at or below N_sealed / 1.3.

### T6 – Arm D only

- **Input fields.** From the A5 pilot record: the name of the primary endpoint chosen after A5, and A5's B vs C
  discordance share on that endpoint, as the A5 record defines it. If the chosen primary is the continuity measure:
  the ledger pass record of the continuity oracle (proposed MG-1111), with goldens CO-1..CO-8 passing and all 12
  planted wrong values detected.
- **Who and when.** Research records it when A5 closes, before the paid pilot. The PM re-checks.
- **Threshold.** Met if the discordance share is at least 0.10 (at least 1 of 9 briefs if A5 uses one pair per
  brief), or the chosen primary is the continuity measure and its oracle is valid as above.
- **What is read.** The discordance share only. Which arm the discordant briefs favour (b against c, or any sign or
  size of effect) is never read for this decision and never written into the decision record.
- **Unknown.** A5 did not run, no primary was chosen, or the record gives no single discordance share for the
  chosen primary.

## 5. Decision table

Apply the steps in order. The first step that applies ends the F2 part.

1. If T1, T2 or T5 is not met: **Release.** F2 and D are "not run". The 80 USD reserve is not committed.
2. Else if T3 and T4 are both met: **Full F2** (S, W, S-nolock).
3. Else (T3 or T4 or both not met): **H2 alone** (S, W). S-nolock and H3 are "not run".

Arm D is added to outcome 2 or 3 only if all of these hold:
- T6 is met;
- D's failure share in the pilot (T2 formula applied to D) is at most 0.20;
- n_fit computed with D's cost added is at least 100. That is: B_D = B' + c_D and K_D = K' + 10 x r_D, where B' and K'
  use only the funded F2 arms; the rest of the T1 formula is unchanged.

Otherwise D is "not run" and its share is released.

**Final n.** n is the T1 formula applied to the funded arms (with D if D is added), capped by T5's brief cap. It is
recorded before the withheld set is opened. The reserve may never raise it later.

**Analysis under H2 alone.** H2 (W - S on E) is analysed by Wilcoxon on E, as registered, at two-sided alpha 0.025,
the same level as the first Holm step. No alpha is moved to H2 because H3 was dropped. The replicate block still
runs on S and W.

**Partial pass in plain words.**
- T3 fails only: the noise between two S samples is too large for a lock ablation to show. Fund H2 alone.
- T4 fails only: S seldom touches locks, so H3 would yield too few discordant briefs. Drop S-nolock and fund H2
  alone.
- Both fail: H2 alone.
- A partial pass never funds S-nolock without S and W, and never funds D without F2.

## 6. Stage-2 and RC1 fields, named before anything is read

RC1 means RP-031 stages 1 and 2, including the second C sample and the variance block. RC1 had no matched W or
S-nolock arm.

**Allowed (read only as sensitivity rows beside T1 and T3; they never change a verdict):**
- per-cell charged USD and reserved USD, per arm, from each arm's wire log or result.json;
- the number of cells and the share of cells refused by the request guard, per arm;
- one within-arm test-retest summary per arm (the second C sample against the first, and the variance block), as
  the RC1 report states it: one share or one ICC per arm, no per-brief values.

**Forbidden (never read for this decision, never written into the decision record):**
- any contrast between two RC1 arms on any outcome, score, adherence value, metric or listening note;
- any p value, confidence interval, effect size or sign of an effect;
- any per-brief or per-song outcome, and any song choice;
- any figure from the withheld set of the 400 USD study, and any primary or secondary outcome of that study;
- A5's direction of effect (section 4, T6).

If a forbidden field is read by mistake before the decision moment, that is a dated deviation. The decision then
uses only the triggers above, and the deviation is reported with it.

## 7. The decision moment

- There is exactly one. It comes after the paid pilot closes and T1–T6 are recorded, and before the withheld set is
  opened and before any main-block paid call.
- The PM puts one decision record to the owner: the six trigger values, each with its inputs, the outcome the
  table in section 5 gives, the final n and the committed amount, and the RC1 sensitivity rows.
- **The owner decides, through the PM.** The owner either accepts the outcome the table gives or releases the money.
  The owner may not fund more arms or a larger n than the table gives. Any other choice is a dated deviation, and the
  part it changes is reported as exploratory.
- The owner's answer is relayed verbatim with its time, as for every approval.
- The decision is not revisited. In particular, nothing F1 shows on fresh briefs may change it.

## 8. Pilot cap (approved)

- Paid pilot: 10 dev briefs x (S, W, S-nolock, D), 40 cells, 16 USD at planning prices.
- Second S sample for T3 (the retest): 10 cells, 3 USD at planning prices (0.30 per cell).
- **Approved cap: up to 20 USD** from the 400 USD study, for the paid pilot and the retest on dev briefs, before the
  funding decision. Nothing else from the 400 USD study is released before the decision moment.
- The pilot runs after X06, because it needs the scoped request builder. Every pilot line runs under the cap-stop
  rule of option 3 section 1.4. No paid call before O17.

## 9. Sealing

- The note is sealed by its commit, made **before A5 starts**. The commit SHA and the file's sha256 at that commit
  are recorded in the PM tracker. That file is the sealed rule.
- A change after sealing is a dated deviation. A change made after A5 has started may narrow funding but never
  widen it.
- If the note is not sealed before A5 starts, every trigger is unknown and the outcome is Release.

## 10. Planted cases

Six hypothetical pilot outcomes, for checking the rule by hand or by a script. All values are invented. They are
not predictions. Prices are max charged USD per cell; "res." is max reserved USD per cell.

| Case | Inputs | T1 | T2 | T3 | T4 | T5 | T6 | Decision |
|---|---|---|---|---|---|---|---|---|
| P1 | S 0.20, W 0.40, Snl 0.20, D 0.25; res. 0.80 each; P = 14. Failures S 0, W 1, Snl 2, D 0 of 10; no uncertain. d_SS 2/10. t_lock 1/10. N_sealed 200, ids pass. A5 d 2/9 | B 1.20, R 27, K 24, Room 245, n_fit 150: met | Snl 0.20 (tie): met | 0.20: met | 0.10 (tie): met | met; cap 150 | met | **Full F2 + D, n = 150.** With D: B_D 1.575, K_D 32, Room 237, n_fit 150 |
| P2 | As P1, but d_SS 3/10, W failures 2/10, A5 d 0/9, primary not continuity | met | W 0.20 (tie): met | 0.30: not met | met | met | not met | **H2 alone (S, W), D not run.** B' 0.90, K' 16, Room 253, n = 150 |
| P3 | S 0.30, W 0.60, Snl 0.30, D 0.40; res. 0.80 each; P = 20. Failures 0-1 per arm; no uncertain. d_SS 1/10. t_lock 0/10. N_sealed 150, ids pass. A5 d 1/9 | B 1.80, R 40.5, K 24, Room 225.5, n_fit 120: met | met | met | 0.00: not met | met; cap 110 | met (0.11) | **H2 alone (S, W) + D, n = 110.** B_D 1.95, K_D 24, Room 225.5, n_fit 110; cap 110 |
| P4 | S 0.60, W 1.20, Snl 0.60; res. 1.50 each; P = 35. All other triggers as P1. A5 shows a large effect in one direction | B 3.60, R 81, K 45, Room 149, n_fit none: not met | met | met | met | met | met | **Release.** D not run. A5's direction changes nothing |
| P5 | As P1, but one W pilot attempt has status `uncertain` | met | not met (uncertain incident) | met | met | met | met | **Release** |
| P6 | As P1, but no custodian certificate at the decision moment, and the second S sample was not run | met | met | unknown: not met | met | unknown: not met | met | **Release.** Step 1 applies before T3 is considered |

Check of P1: n_fit x B = 150 x 1.20 = 180 <= 245; with D 150 x 1.575 = 236.25 <= 237. Check of P3: 120 x 1.80 = 216
<= 225.5 and 130 x 1.80 = 234 > 225.5; with D 110 x 1.95 = 214.5 <= 225.5 and 120 x 1.95 = 234 > 225.5; brief cap
150 / 1.3 = 115.4, so 110. Check of P4: 60 x 3.60 = 216 > 149.
