# XC-15: independent Holm recompute for the 17 registered contrasts

**Note (2026-12-12):** the arithmetic below stands. Its premise that E04 carries no evidence was wrong and is withdrawn by rulings
§184, so the rows with E04 at p = 1 are a sensitivity check that the paper does not print.

Date: 2026-12-12 (~14:10 EST). Author: research analyst. Status: recomputed by research; waiting for the frozen claim
table (XC-12). The frozen tool's output was not looked for or read. All values are exploratory.

## Result in short

- Seven of 17 members have a Holm-adjusted p (m = 17) below 0.05: E02, E03, E04, E05, E06, E08, E47.
- Within its own family (the value that decides an entry), eight members are below 0.05: the same seven and E50.
- All 17 pairs of values in section 7.4 of `rev11-fill-sheets.md` agree with this recompute.
- Entering E04 at p = 1 changes no other member's decision. It does change seven other m = 17 values, and it takes the
  count of newly backed reasons from six (the frozen threshold) to five (below it). Rulings §176 needs a correction.

## 1. Registered family

Source: `scripts/experiments/multiplicity_registry.json`. Membership was read from its `families` block (kind
`confirmatory`) and checked against its entries of weight `contrast` with a family: both give the same 17 entries in 16
families. Every family has correction `holm` and alpha 0.05. Only C13-R1 has two members (E43, E59); the rest have one.
The value across all 17 uses m = 17 as `claim-table-rules.md` R3 and R4 state: a member that is not run or not estimable
stays in the count with p = 1.

| Frozen file | sha256 of the committed blob (LF) | sha256 of the Windows working copy (CRLF) |
|---|---|---|
| scripts/experiments/multiplicity_registry.json | 7b3c1117af7c2ca2a4b140b8b0a024125526396baac6ee501a34400e3d0cb522 | 99c3e76da23144a4c1158c10a52e08df09df1058331ff9bc91bb884b3fcad43c |
| docs/lab/engineering/rounds/round6/claim-table-rules.md | 4c3d727d159da169814542f27c688f50c74581651ecd159371e1daf7d5c347ad | 72bacfe03cf5185cfa9eb4af95e970616edb6fa84af9e54ee099ecbb5677086b |
| docs/lab/paper/v2/decision-rules.md | 0167073dc26c1ef423de0ee4e58a86adcf638d8fa4daf4c8d3d44017880babcd | a9d2e16c73eda2288fd374791d72e4e1cd1773c0d1e6cb84bc31ac46006422fa |
| docs/lab/round6/experiments-r6.md | b3db5f17d84824be26fb6cdd1b824f7cf0fc09011171c3f13ffe5dcf1023deba | d77819aeb7f3e21d3aaa33f4347cc1c1b4532110e4f464f5be3d99eca85f9a4c |

Each blob is the same at the frozen commit 3190b5597 and on this branch. The claim-table rules hash equals the one in
`frozen.json`; the decision-rules hash equals the one in `specs/rp-184-paper-v2-prebuild/status.md`.

## 2. Inputs

Folder root: `C:/GIT/MidiGenesis-out/rc1/offline` (read only). Each file says `of_record` true and mode `registered`, its
`entry_sha256` equals `frozen.json`, and its file hash equals section 7.2 of the fill sheets.

| Entry | Record file | sha256 of result.json | Outcome | Raw p in the file | p entered |
|---|---|---|---|---|---|
| E02 | E02-r2/E-02 | d4d0cc18dafe85f0c32309722b87bbdef2912727e1c9e130b848c1997b778021 | support | 6.103515625e-05 | same |
| E03 | E03-r2/E-03 | 4f333cf11a0262d07e2173df0026d66e694933916f05d2a495f81fcfc9317bdf | null | 0.000573277473449707 (largest of 5) | same |
| E04 | E04-r2/E-04 | 18f0dcdb180cf17f988375860ab5e9210b7fc93ce35b1cc73ab0c8f0e6bf13f8 | support | 0.0 (limit p) | same |
| E05 | E05-r2/E-05 | 61441394992f6e9dd413e17c8ca39fa2c6d17b14767fb5c8d557c79adb3fbc92 | support | 4.3068839852573004e-14 | same |
| E06 | E06-r2/E-06 | 75b535a55acf5d55451b271c2a1b94ed2bff73ad7b739442ddeecac0094b40b6 | support | 1.873927703884808e-14 | same |
| E08 | E08-r2/E-08 | 951d8eaa38735ab80eb502143ccc90c6ad9078dfe2d10fc13bf6303a1476018f | support (losses 0 of 1,000) | 4.317124741065786e-05 | same |
| E10 | E10-r2/E-10 | 33671abc9de1500cc18bb29024da868858cd5eebb5e7bcd1241efa4483285588 | null | 0.125 | same |
| E17 | E17-r2/E-17 | 54fdf5625dcc43c88587e4e20959030907d65f106dfbc4ba603d0379429e4f09 | null | 1.0 | same |
| E29 | E29-r2/E-29 | 011070981f8192ccd795f4f8c2921de7a4557c8a42ab60577937584eefd0a203 | not_estimable | 1.0 | 1 by rule |
| E31 | E31-r2/E-31 | 1de460edaf724a84c0ca2c9047d64e4397c3fea953dba6908e8adfdd36c5885c | not_estimable | none | 1 by rule |
| E32 | E32-r2/E-32 | 48cd079c3f76a7b103a0f52af06e490d3059be02dc3b953286b828702fad3308 | not_run | none | 1 by rule |
| E43 | none | none | not_run, holdout_sealed | none | 1 by rule |
| E47 | E47-r2/E-47 | d0b212c547337dee7508e16badaa52ca3f2644c0638a6aab270a7ffce0ab5760 | support | 0.00013905763626098633 | same |
| E50 | E50-r2/E-50 | 80fcf3c559eaf3dccb0ae54bfe8df8a1613db594829a792385e10c6bc8adedc5 | support | 0.04162065205950783 | same |
| E52 | E52-r2/E-52 | 94e056d3e4c435277cc9387513cf16badeac9cb07af0d4ae95a0ce59c24bd320 | not_run | none | 1 by rule |
| E59 | E59-r2/E-59 | 31b0218d15445c26a16f167ab56215780cca5cd0b032338932ebe14ad22ec57b | contrary | 1.0 (largest of 3) | same |
| E63 | none | none | not_run, holdout_sealed | none | 1 by rule |

No entry used a fallback method. Five raw p values have a closed form, and all five are equal to the stored number: E02
0.5^14, E05 0.95^600, E06 0.9^300, E08 0.99^1000, E10 0.5^3.

Other files read for the grades: E39-r3/result.json
(7a340354e20857c6170ec03023d662bec426eb674987a9fee54c009b875c30e7), and the `contrary` checks E41-r2
(bc006166b2b1f7578fdd95fae4c6ab9283f5269fb71845c5adca4f063a5eeaa1), E49-r2
(2c84a74a8265192d6c88e380bffc500382c4bd4bda5e84a4feef76d2f42f268d) and E64-r2
(3d1f30a512d063523a2f5c6fdc6e9beab4a9306647d6e65ec4c2175473686fd9).

## 3. Method and hand example

Sort the p values from smallest to largest. Multiply the first by m, the second by m - 1, and so on. Each adjusted value
is the largest product so far (running maximum), and never more than 1. The script uses exact fractions and no
statistics package. It lives in the analyst's scratch folder, not in the repository (sha256
c76ef2c4a9b16a45bab8712775bac74f2b9ab50423551707fbf02cfabee0b7ce).

Hand example with m = 4 and A 0.04, B 0.01, C 0.03, D 0.60:

| Order | Member | p | Multiplier | Product | Adjusted |
|---|---|---|---|---|---|
| 1 | B | 0.01 | 4 | 0.04 | 0.04 |
| 2 | C | 0.03 | 3 | 0.09 | 0.09 |
| 3 | A | 0.04 | 2 | 0.08 | 0.09 (running maximum) |
| 4 | D | 0.60 | 1 | 0.60 | 0.60 |

The script gives the same four values. A second example (0.6 and 0.7, m = 2) gives products 1.2 and 0.7, and both
adjusted values are 1 (cap and running maximum).

## 4. Sorted table, m = 17, and the E04 sensitivity check

The last three columns are a **sensitivity check, not the registered result**: E04 enters at p = 1 instead of 0.0.

| Order | Entry | Raw p | Multiplier | Product | Holm-adjusted p (m = 17) | Below 0.05 | Multiplier, E04 at 1 | Adjusted, E04 at 1 | Below 0.05, E04 at 1 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | E04 | 0.0 | 17 | 0 | 0 | yes | tied at 1 | 1 | no |
| 2 | E06 | 1.87392770e-14 | 16 | 2.99828433e-13 | 2.99828433e-13 | yes | 17 | 3.18567710e-13 | yes |
| 3 | E05 | 4.30688399e-14 | 15 | 6.46032598e-13 | 6.46032598e-13 | yes | 16 | 6.89101438e-13 | yes |
| 4 | E08 | 4.31712474e-05 | 14 | 6.04397464e-04 | 6.04397464e-04 | yes | 15 | 6.47568711e-04 | yes |
| 5 | E02 | 6.10351563e-05 | 13 | 7.93457031e-04 | 7.93457031e-04 | yes | 14 | 8.54492188e-04 | yes |
| 6 | E47 | 1.39057636e-04 | 12 | 1.66869164e-03 | 1.66869164e-03 | yes | 13 | 1.80774927e-03 | yes |
| 7 | E03 | 5.73277473e-04 | 11 | 6.30605221e-03 | 6.30605221e-03 | yes | 12 | 6.87932968e-03 | yes |
| 8 | E50 | 0.0416206521 | 10 | 0.416206521 | 0.416206521 | no | 11 | 0.457827173 | no |
| 9 | E10 | 0.125 | 9 | 1.125 | 1 | no | 10 | 1 | no |
| 10-17 | E17, E29, E31, E32, E43, E52, E59, E63 | 1 | 8 to 1 | 8 to 1 | 1 | no | tied at 1 | 1 | no |

Family values: for the 15 one-member families the Holm-adjusted p is the raw p. For C13-R1 (m = 2) E43 and E59 both enter
at 1 and both stay at 1.

## 5. Does any other member depend on E04?

Rulings §176 says the report states that "the family's other members do not depend on it". Checked in three parts:

1. **Family values: correct.** E04 is the only member of C15-R2, so no other family value uses its p.
2. **Values across the 17: wrong.** E04 takes the first Holm step, so the others start at multiplier 16. Without it, E06
   starts at 17 and E02, E03, E05, E06, E08, E47 and E50 all rise. No decision at 0.05 changes.
3. **Count and threshold (rule RL-1): wrong.** The frozen threshold is at least six newly backed reasons. The count is six
   as registered (C02-R1, C04-R3, C05-R2, C07-R3, C09-R1, C15-R2) and five without E04. The threshold is met only because
   of the one member that carries no evidence.

Suggested wording for the ruling: "No other member's decision depends on E04, and no other family value uses it. The
m = 17 values do, and the threshold of six newly backed reasons is met only with E04 counted." The ruling is the research
lead's; it was not edited here.

## 6. Differences found

1. **Holm values:** none. The result files hold no computed Holm value (only the predicate text), E39's
   `frozen-beside.json` has them empty, and all 17 family and 17 m = 17 values of fill-sheet section 7.4 equal this
   recompute at the six digits printed there.
2. **Registry hash:** the fill sheets cite 99c3e76d... for the registry. That is the Windows working copy; the committed
   blob is 7b3c1117.... The content is the same apart from line endings. XC-12 should say which form it cites.
3. **E03:** its support predicate holds as written (p and all five rho medians), but the falsifier also covers dead zones
   and the result is `null`. This recompute follows the recorded outcome. If the XC-12 table evaluates only the predicate
   text, it will list C16-R1 as newly backed, and the count would be seven (six without E04).
4. **Rulings §176:** the statement on other members is wrong in parts 2 and 3 of section 5.
5. **E50:** holds in its family (0.0416, m = 1) but not across the 17 (0.416). This is no conflict: the family value
   decides the entry, and the m = 17 value is for the count only.

## 7. How the grades were reached

Grades in technical-report.md section 7.2 start from the merged regrade worksheet and apply `decision-rules.md` as
frozen. E26 was not run, so M-3 stops every new link and no grade rises. Four reasons drop from A to B: C13-R3 (E10),
C16-R1 (E03) and C17-R3 (E17) through O-3, and C05-R3 through W-2, because check E49 ended `contrary` and the worksheet
lists it there. C13-R1 falls through E59 (O-4): grade C when the frozen narrowing is in the paper, D until then. Claim
C13 follows it; no other claim of the 16 family reasons changes grade.

## 8. Open

- XC-12: compare the R6-242 family table and the frozen-binary Holm call with sections 2 and 4. Stop on any mismatch.
- XC-20: confirm the C13-R1 narrowing, then settle C or D for E59's row.
- Research lead: correct rulings §176, and decide how the threshold sentence is printed.
