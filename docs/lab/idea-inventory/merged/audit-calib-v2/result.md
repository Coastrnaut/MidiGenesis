# Calibration v2: unblinded result (Codex fresh reader against the two Claude readers and the prior verdicts)

- **Codex scores:** review/discovery docs/lab/engineering/idea-inventory/reader-receipts/codex-calib-v2.tsv:2-46. The sha256 of the whole file is e29f2ed7c9d80c4c68810839ebe63194523f07700c23fe39898a4aef84a66878, verified by research before unblinding and matching Codex's seal.
- **Key:** the v2 locator table (sealed sha ea291cd5…3623) maps each new block and letter to the v1 block and item. The v1 key (c189aff6…7bf0) supplies the prior verdicts.
- **Readers:** R1 and R2 are the two same-model Claude readers of v1, scored on the v1 packet. "Prior" is the verdict that the original reader (research, engineering or Codex) gave the passage in the inventory.
- **Rules (PM, 11.7.90):**
  - The denominator stays at 45 in the full sample.
  - C22's candidate ids are not remapped.
  - Agreement between readers is not correctness. No reader here is a gold standard.
- **Item columns:** "same item" counts only the blocks where both readers in the pair say `a`.

### All 45 blocks (n=45)
| pair | block verdict agree (raw) | with none counted as c | same item where both say a |
|---|---|---|---|
| cx-r1 | 27/45 | 33/45 | 6/6 |
| cx-r2 | 26/45 | 31/45 | 6/6 |
| cx-pr | 11/45 | 14/45 | 3/3 |
| r1-r2 | 42/45 | 42/45 | 11/11 |
| r1-pr | 9/45 | 16/45 | 6/6 |
| r2-pr | 12/45 | 19/45 | 8/8 |
- cx verdicts: a 6, b 21, c 8, none 10
- r1 verdicts: a 11, b 9, c 4, none 21
- r2 verdicts: a 13, b 10, c 4, none 18
- pr verdicts: a 14, b 14, c 17

### Excluding verdict-cued C29, C41, C43 (n=42)
| pair | block verdict agree (raw) | with none counted as c | same item where both say a |
|---|---|---|---|
| cx-r1 | 24/42 | 30/42 | 5/5 |
| cx-r2 | 23/42 | 28/42 | 5/5 |
| cx-pr | 9/42 | 12/42 | 2/2 |
| r1-r2 | 39/42 | 39/42 | 10/10 |
| r1-pr | 7/42 | 14/42 | 5/5 |
| r2-pr | 10/42 | 17/42 | 7/7 |
- cx verdicts: a 5, b 19, c 8, none 10
- r1 verdicts: a 10, b 7, c 4, none 21
- r2 verdicts: a 12, b 8, c 4, none 18
- pr verdicts: a 13, b 13, c 16

### Excluding all seven flagged blocks (n=38)
| pair | block verdict agree (raw) | with none counted as c | same item where both say a |
|---|---|---|---|
| cx-r1 | 22/38 | 28/38 | 4/4 |
| cx-r2 | 21/38 | 26/38 | 4/4 |
| cx-pr | 8/38 | 10/38 | 1/1 |
| r1-r2 | 35/38 | 35/38 | 8/8 |
| r1-pr | 6/38 | 12/38 | 4/4 |
| r2-pr | 9/38 | 15/38 | 6/6 |
- cx verdicts: a 4, b 17, c 8, none 9
- r1 verdicts: a 8, b 7, c 4, none 19
- r2 verdicts: a 10, b 8, c 4, none 16
- pr verdicts: a 11, b 13, c 14

### Per block
| new | old | stratum | Codex | R1 | R2 | prior | Codex item | R1 item | R2 item | prior item |
|---|---|---|---|---|---|---|---|---|---|---|
| C01 | K36 | paper/code-tool | b | none | none | a | MG-798 |  |  | MG-798 |
| C02 | K34 | paper/run-record | a | a | a | b | RP-164 | RP-164 | RP-164 |  |
| C03 | K35 | reference-design/spec-plan | b | none | a | a | MG-296 |  | MG-296 | MG-296 |
| C04 | K27 | eng-plans-records/literature | none | none | none | b |  |  |  |  |
| C05 | K38 | reference-design/spec-plan | none | none | none | a |  |  |  | MG-1069 |
| C06 | K14 | reference-design/run-record | none | none | none | b |  |  |  |  |
| C07 | K29 | eng-plans-records/spec-plan | b | b | b | c |  |  |  |  |
| C08 | K20 | eng-plans-records/literature | b | none | none | b |  |  |  |  |
| C09 | K33 | reference-design/run-record | b | none | none | c |  |  |  |  |
| C10 | K40 | paper/literature | none | none | none | a |  |  |  | MG-1054 |
| C11 | K02 | eng-research-register/literature | b | a | a | a | MG-495 | MG-495 | MG-495 | MG-495 |
| C12 | K43 | eng-plans-records/code-tool | c | c | c | b |  |  |  |  |
| C13 | K11 | reference-design/spec-plan | none | none | none | c |  |  |  |  |
| C14 | K10 | experiment-rounds/code-tool | a | a | a | a | MG-828 | MG-828 | MG-828 | MG-828 |
| C15 | K16 | experiment-rounds/run-record | c | none | a | a |  |  | MG-255 | MG-255 |
| C16 | K45 | paper/code-tool | c | none | none | b |  |  |  |  |
| C17 | K07 | eng-plans-records/spec-plan | b | b | b | a | MG-1029 | MG-1029 | MG-1029 | MG-1029 |
| C18 | K39 | paper/literature | none | none | none | c |  |  |  |  |
| C19 | K28 | eng-plans-records/code-tool | c | c | c | c |  |  |  |  |
| C20 | K01 | eng-plans-records/run-record | b | b | b | a | MG-1097 | MG-1097 | MG-1097 | MG-1097 |
| C21 | K15 | eng-plans-records/spec-plan | a | a | a | a | MG-878 | MG-878 | MG-878 | MG-878 |
| C22 | K31 | paper/run-record | b | none | none | a | RP-184 |  |  | MG-1111 |
| C23 | K41 | research-review/code-tool | b | c | c | b | RP-203 |  |  | RP-203 |
| C24 | K23 | eng-support/code-tool | none | none | b | b |  |  | MG-615 |  |
| C25 | K08 | eng-support/run-record | b | b | b | c | MG-334 | MG-334 | MG-334 |  |
| C26 | K42 | eng-support/spec-plan | b | a | a | a | MG-1108 | MG-1108 | MG-1108 | MG-1108 |
| C27 | K30 | experiment-rounds/spec-plan | b | a | a | a | MG-799 | MG-799 | MG-799 | MG-799 |
| C28 | K09 | experiment-rounds/code-tool | a | a | a | b | MG-650 | MG-650 | MG-650 |  |
| C29 | K18 | eng-support/run-record | b | b | b | b | MG-1141 | MG-1141 | MG-1141 |  |
| C30 | K17 | experiment-rounds/code-tool | c | none | none | c |  |  |  |  |
| C31 | K13 | paper/run-record | b | b | b | c | MG-061 |  |  |  |
| C32 | K32 | eng-research-register/literature | b | b | b | c |  |  |  |  |
| C33 | K24 | experiment-rounds/spec-plan | b | a | a | b | MG-803 | MG-803 | MG-803 |  |
| C34 | K05 | experiment-rounds/spec-plan | b | a | a | c | MG-657 | MG-695 | MG-695 |  |
| C35 | K44 | experiment-rounds/run-record | none | none | none | b |  |  |  |  |
| C36 | K21 | eng-support/code-tool | c | none | none | c |  |  |  |  |
| C37 | K03 | reference-design/code-tool | c | none | none | c |  |  |  |  |
| C38 | K12 | research-review/code-tool | a | a | a | c | MG-1129 | MG-1129 | MG-1129 |  |
| C39 | K25 | reference-design/code-tool | b | c | c | c | MG-651 |  |  |  |
| C40 | K19 | reference-design/code-tool | c | none | none | b |  |  |  |  |
| C41 | K04 | eng-support/run-record | a | a | a | a | MG-833 | MG-833 | MG-833 | MG-833 |
| C42 | K26 | paper/literature | none | none | none | b |  |  |  |  |
| C43 | K22 | eng-support/spec-plan | b | b | b | c |  |  |  |  |
| C44 | K37 | eng-research-register/literature | b | b | b | c |  |  |  |  |
| C45 | K06 | eng-plans-records/run-record | none | none | none | c |  |  |  |  |

All three readers say none: 9 (C04, C05, C06, C10, C13, C18, C35, C42, C45); prior verdicts on those: a 2, b 4, c 3

Prior (row) x Codex (col): a->a: 3; a->b: 8; a->c: 1; a->none: 2; b->a: 2; b->b: 4; b->c: 3; b->none: 5; c->a: 1; c->b: 9; c->c: 4; c->none: 3

## Reading

- **Different readers, different results.**
  - Codex agrees with each Claude reader on 26-27 of 45 blocks (31-33 when `none` counts as `c`).
  - The two Claude readers agree with each other on 42 of 45 blocks.
  - So same-model agreement overstates how stable the verdicts are.
- **The main split is "none" against "b".** Codex calls 21 blocks b and 10 none; the Claude readers call 9-10 b and 18-21 none. Codex more often sees an ask that an item could be amended to cover, where the Claude readers see a record.
- **Agreement with the prior verdicts is low for every reader:** 9-12 of 45 raw, 14-19 with `none` counted as `c`. The prior a verdicts are the least stable: Codex keeps 3 of 14 as a and moves 8 to b.
- **Where two readers both say a, they always name the same item,** in every pair and every cut. The disagreement is about whether an item fully covers the ask, not about which item is closest.
- **The two sensitivity cuts don't change the picture.** Excluding the 3 verdict-cued blocks or all 7 flagged blocks leaves the same pattern.
- **Nine blocks are "none" for all three readers.** Their prior verdicts were a ×2, b ×4 and c ×3. These are candidates for the ask-vs-record rule.
- **No rates are projected to the corpus.**
