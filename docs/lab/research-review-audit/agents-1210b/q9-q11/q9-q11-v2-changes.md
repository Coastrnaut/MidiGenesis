# Q9-Q11 rule and case files v2: change list (b164 C1-C4)

Doc-only research text, 2026-12-10 (EST), outcome-blind (no run output, cells file, rulings file or MidiGenesis-out
content read). Nothing built, run, sent, spent or committed by the writer. Source of every item:
`agents-1210b/b164-v6.7-h1-readiness.md` §4 (C1-C4) and §7. v1 files (`q9-rule.md`, `q9-cases.md`, `q10-rule.md`,
`q10-cases.md`, `q11-rule.md`, `q11-cases.md`, `q9-fallback-record.md`, `q11-variant-record.md`) are not edited. Where
a v1 rule file and design v6.7 conflicted, the rule file was aligned to the design; no owner obligation, no-go or
owner-words requirement was added. Design v6.8 (`b105/part-1-design-v6.8.md`) names the six v2 files in §6 and holds
their sha256 values as lock-block fields (§23a), filled at H1.

## Changes

| Id | File | Change |
|---|---|---|
| C1 | q9-rule-v2 §1, §12; q9-cases-v2 L09-L14 | Fallback is automatic, as design v6.7 §8 L134-135: fairness shown = Q9R PASS on Q9-1, Q9-2 and Q9-3 recorded before H2; otherwise 9c is descriptive in every cell of both arms and 9a/9b stay in Q. Nobody chooses; no owner words; the H2 record states the branch. Removed: the owner-words branch, "Without a Q9R PASS or the owner's words, registration is blocked" and the default registration block. v1 `q9-fallback-record.md` is not used. Cases L09-L12 restated for the automatic rule; L13 (PASS before H2 = primary) and L14 (a branch that does not follow the Q9R record state = refused) added |
| C2 | q9-rule-v2 §1, §2, §9, §10 | "before freeze" -> "before H2": the 9d screen runs on the final binary (design §21 item 4), after the MG-060 row is in R_inj. R_inj's MG-060 row is the MG-060 output of the pinned final binary, with the final binary hash as its producing build; R and every other R_inj row are hashed before the first writer input; the complete list hash is the H2 "reference-list hash". Collisions and threshold moves are resolved and logged before H2 |
| C3 | q9-rule-v2 §13.4; q9-cases-v2 C21 | Q9-C21 keeps its verdict (9c = 0 by coverage), recomputed: changing the pitch of event 8k makes events 8k and 8k+1 near mismatches; offset 0 compares only `below`, empty for single notes; so the maximal near runs are [1..8], ..., [57..64], each of length 8 with one mismatch, covering 64/64. Stated as the rule's ruled outcome, not open; confirmed by the non-writer Q9R review that follows (its recomputation of every case, Q9-3). A Q9R disagreement leaves Q9-3 without a PASS, so the automatic fallback applies; the rule is never revised after H1 |
| C4 | q10-rule-v2 §1, §6-§8, §10; q11-rule-v2 §6, §8, §10; q10-cases-v2; q11-cases-v2 | `ambiguous`, the instrument flag and `halt` are scoring and reporting classes only. The only pilot no-go from these files is design v6.7 G2(b) (L776 cell "any instrument failure"): a song whose Q10 or Q11 class is instrument-caused. Ambiguous songs, instrument flags on model-caused songs and halt labels add no no-go (a halt's stop counts only where §11/§12/§17 already count it). Ambiguous counts as instrument only in the §18 instrument-excluded sensitivity. Missing wire records follow v6.7 L128 (instrument): Q10 R7-6c and X03, Q11 N01, N14 and N22 move from ambiguous to instrument. Ambiguous now means a record defect whose wire record is present and shows no intact answer (Q10 X05, X06 added; Q11 N16, N18). Exporter defects follow v6.7's two-class rule: the instrument class is limited to sidecar and wire fields, so an exporter defect is model-caused with a product-defect flag and stays a failure in the sensitivity. The q11 §6 variant-B Q10 clause did not match design v6.7 §6 L102-105 (B = Q1..Q10, Q11 descriptive, no Q10 change) and is removed; the q11-cases B column now reads "Q10 own" for every row. Pilot dry-run reports: Q10-P02 and Q10-P04 change from no-go to "go on this criterion", Q10-P05 added (missing wire record, no-go); Q11 G01-G05 added; Q10 sensitivity rows S01-S04 added |
| A (b164 §4 advisory) | q11-rule-v2 §2, §10.5 | The failing stop-reason list is fixed in the file at H1; a stop value the H2-pinned API/SDK adds is non-failing; a list change after H1 is a new design (v1 said "added before H1" while citing a version pinned only at H2) |
| - | all six | Header: v2 status, sha256 is a design v6.8 lock-block field, a change after H1 is a new design; design references updated to v6.8 sections (numbering unchanged from v6.7) |

## Script recheck (every case against the v2 rules)

`python -I`, stdlib only, exact integers. A 9c engine implementing q9-rule-v2 §3-§6 literally (integer quantisation,
events, exact and near maximal runs per diagonal with the offset-0 rule and the any-12-window mismatch rule, the
triviality filter, thresholds, coverage union) was run on concrete fixtures for 44 of the 52 Q9 song cases (every 9c
case; the 8 others are 9a/9b-only), built from a generated RA (64 events, all v2 conventions checked) and RC. The Q10
classifier (q10-rule-v2 §6-§8) and the Q11 window classifier (q11-rule-v2 §3-§4, §8) were run on each row's encoded
facts. Result: **0 mismatches** over Q9 52 song + 14 list/record rows, Q10 45 song + 5 pilot + 4 sensitivity rows, Q11
22 negative + 10 positive + 5 pilot + 4 variant rows; totals Q9 primary 25/27, fallback 46/6; Q10 causes none 9, model
19, instrument 15, ambiguous 2; Q11 classes model 10, instrument 9, ambiguous 2, halt 1.

The recheck found that the v1 constructions did not pin down where a copied span sits, and the near rule (one mismatch
per 12-event window) lets every copy inside longer tracks extend by one mismatching event at each end. Under the rule as
written this changed v1 expectations for C26 (union above 50%, so a fail) and C50 (a 23-run extended to 24 or 25, so a
fail). The rule was not changed; the case constructions were made exact so the stated values hold:

- conventions: "original" = no exact run >= 2 and no near run >= 3 (a near run of 2 always exists); original events use
  IOIs 5-7; filter cases use whole pattern R tracks; a "near extension" note; the builder check allows the one-event
  extensions; RA's retrograde has no 8-run, exact or near;
- C26/C27: runs placed back to back from the track start, the last run ending at RA 64, union 49 / 50 (sum 53);
- C50/C51: the transposed RA 1-23 / 1-24 as the track's last events (no extension possible);
- C35: copy at the track start; the near run [15..25] also counts, coverage 25% (v1 said 24%; verdict unchanged);
- C29, C48: coverage text includes the extensions (at most 31%, 42.5%; verdicts unchanged); C33 notes merged onsets;
  C21 notes the builder keeps every 8-run filtered in; C36 "after freeze" -> "after H2", "T-arm" -> "GEN-arm".

## Records not used under v2

- `q9-fallback-record.md` (v1 Q9-4 template, owner-words branch, "registration blocked while open"): superseded by
  q9-rule-v2 §12; the branch is an H2 record entry.
- `q11-variant-record.md` line "Q10 B-only clause in force": void (q11-rule-v2 §6); the record's other fields stand.

## sha256 (working-tree bytes = git blob bytes, LF, 0 CR)

```
q9-rule-v2.md   01474f7d74ff0771fa3d8e2bffc97dce049fadee3b6a03c34b1c42f71ff2405e
q9-cases-v2.md  85333f01766bd15e57257514f822c3261c8e2256880988a20d6df12f57bfac93
q10-rule-v2.md  01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3
q10-cases-v2.md fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263
q11-rule-v2.md  e11ad88baadd4e4548de24c03c923ef649cb4e0a7f51dbd7328e43658b8e15a5
q11-cases-v2.md 3d8f29c9d6364c46ac1d249bfa8e1a868e4a54038b6f9e311cbe0a97bbd0b827
```
These are the values for the design v6.8 lock-block fields "q9-rule hash" to "q11-cases hash" if the files are
committed unchanged; the field is always the sha256 of the git blob at the H1 commit.
