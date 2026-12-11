# b120: citation audit of the statistical methods in the 400 USD study design v6.1 / v6.2

Doc-only research check, 2026-12-10 (EST). Outcome-blind: only `b105/part-1-design-v6.1.md` and
`b105/part-1-design-v6.2.md` (draft, untracked at the time of the audit) were read, plus the earlier research checks they
cite (b11, b98 part 2). No run output, cells, RC1 result, holdout path or rulings file was read. No build, binary, token or
paid call. Arithmetic: a standard-library `python -I` scratch script (scratchpad, not committed).
Labels: **V** = checked against the source page or recomputed here; **R** = read from the abstract or metadata only;
**U** = not checked. Bibliographic data of every reference below were confirmed through the Crossref works API (V for
author, year, title, journal, volume, pages, DOI); abstracts through OpenAlex.

## Summary

- Methods and rules audited: **12**. Supported **7**, partly supported **3**, unsupported (internal rule with no
  external source, correctly so) **1**, misattributed / mis-stated **1**.
- **One numeric error (blocker for v6.2 §16 text):** "each t_a's exact one-sided 95% Clopper-Pearson upper limit
  (realized 0.10 at 100 pairs allows up to 0.176)". The one-sided 95% Clopper-Pearson upper limit for 10/100 is
  **0.1637**; **0.176** (0.1762) is the one-sided **97.5%** limit, i.e. the upper end of the two-sided 95% interval.
  Fix either the word ("two-sided 95%" / "one-sided 97.5%") or the number (0.164). v6.1 has no Clopper-Pearson text.
- Methods named in the brief but **not used** in v6.1 or v6.2 (grep for each name = 0): exact Wilcoxon signed-rank,
  Hodges-Lehmann shift, percentile bootstrap, Holm or any multiplicity adjustment, group-sequential / alpha-spending,
  specification curve or multiverse, equivalence test (the design says "no equivalence test"). No citation is needed for
  them; adding one would be a misattribution.
- No primary statistics PDF is cached in `docs/lab/pdf` (the Newcombe/Clopper/McNemar grep of the .txt extracts hits
  only secondary ML papers). Newcombe 1998 was read page by page in b11 from a public copy (sha256 recorded there). The
  source register (`docs/lab/engineering/research/register/sources/`) has no entry for any method below; suggested
  register rows are at the end.

## Per-method table

### 1. Newcombe method 10 paired-difference interval (primary, §16; v6.1 §16 same)
- Claim: 95% interval for the paired difference d\* by Newcombe's method 10 (square-and-add of Wilson limits with a
  continuity-corrected phi).
- Source: Newcombe RG. Improved confidence intervals for the difference between binomial proportions based on paired
  data. *Statistics in Medicine* 1998;17(22):2635-2650. doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C
- Support: p. 2639 method definitions 8-10 (method 10 = method 8 with phi numerator max(eh - fg - n/2, 0) if eh > fg);
  pp. 2641-2642 Table III (b11, V). Re-check here: (20, 12, 2, 16) gives 0.0562 to 0.3292 (m10) and 0.0618 to 0.3242
  (m8), equal to Table III (V).
- Verdict: **supported**. Note: Table III, not Table II (b98 part 2 §1 correction stands).
- Suggested text: "95% confidence interval for the paired difference by Newcombe's method 10 (hybrid score with
  continuity-corrected phi; Newcombe 1998, method 10, p. 2639)".

### 2. Newcombe method 8 (sensitivity, §18)
- Source and page: as 1, p. 2639 (plain phi). Table III method-8 column reproduced 18/18 in b11 (V).
- Verdict: **supported**. Keep b98's rule that a degenerate 0-to-0 method-8 interval is never printed as "exactly 0".
- Suggested text: "Sensitivity: Newcombe (1998) method 8 (uncorrected phi)".

### 3. Wilson score limits inside methods 8/10 (implicit)
- Source: Wilson EB. Probable inference, the law of succession, and statistical inference. *JASA* 1927;22(158):209-212.
  doi:10.1080/01621459.1927.10502953 (metadata V; page with the formula U, the closed form is the standard one used in b11).
- Verdict: **supported** (as the component Newcombe builds on, p. 2639). Cite only if the paper spells out the formula.

### 4. Exact McNemar test (shown when min(f, g) <= 2, §16; sensitivity §18)
- Claim: two-sided exact conditional binomial test on the discordant pairs (b98 part 2 §1: 2 x smaller tail, capped at 1).
- Sources: McNemar Q. Note on the sampling error of the difference between correlated proportions or percentages.
  *Psychometrika* 1947;12(2):153-157. doi:10.1007/BF02295996. Fagerland MW, Lydersen S, Laake P. The McNemar test for
  binary matched-pairs data: mid-p and asymptotic are better than exact conditional. *BMC Med Res Methodol* 2013;13:91.
  doi:10.1186/1471-2288-13-91.
- Support: McNemar 1947 gives the test on discordant pairs (the large-sample form; the exact conditional version is the
  binomial test on f of f + g with p = 1/2, U for page). Fagerland 2013 abstract (R): the exact conditional test "did not
  perform well" (conservative) in 9595 scenarios; the mid-p test is recommended.
- Verdict: **partly**. "McNemar" alone credits McNemar with the exact version; cite both. The design's use (a robustness
  row, never a substitute primary) matches Fagerland's finding and b98's simulation (0.72 vs 0.79 power). Optional: add
  the McNemar mid-p p-value beside it; not a design change, a reporting addition.
- Suggested text: "the exact conditional McNemar test (McNemar 1947; exact binomial form as described in Fagerland et al.
  2013), which is conservative".

### 5. "One-sided-discordance coverage caveat" (§16)
- Claim: method 10 under-covers when all discordance runs one way.
- Source: internal simulation, b98 part 2 §3 (0.926-0.942 at D = 0.10-0.20; 0.881 at n = 100, D = Delta = 0.02; I).
  Newcombe 1998 evaluates coverage by enumeration (Section 5, pages U) but the specific one-sided figures are b98's.
- Verdict: **partly** (true for this design's grid; no external source states these numbers). Cite b98 as the source and
  Newcombe 1998 only for the method; do not attribute the coverage numbers to Newcombe.

### 6. min(f, g) <= 2 trigger for showing exact McNemar (§16)
- Verdict: **unsupported by literature, correctly internal** (a reporting rule). Label it as the study's own rule; no
  citation.

### 7. Clopper-Pearson one-sided upper limit for t_a (§16, v6.2 only)
- Source: Clopper CJ, Pearson ES. The use of confidence or fiducial limits illustrated in the case of the binomial.
  *Biometrika* 1934;26(4):404-413. doi:10.1093/biomet/26.4.404. Conservativeness: Brown LD, Cai TT, DasGupta A.
  Interval estimation for a binomial proportion. *Statistical Science* 2001;16(2):101-133. doi:10.1214/ss/1009213286.
- Support: the exact (beta-quantile) limit; recomputed here by binomial-tail bisection.
- Verdict: **misattributed number / mis-stated level**: one-sided 95% upper for 10/100 = **0.1637** (V); 0.1762 is the
  97.5% one-sided limit (V). The method citation itself is right. For the funded floor, 12/120 gives 0.157 (one-sided 95%).
- Suggested text: "information only: each t_a's exact one-sided 95% upper limit (Clopper and Pearson 1934); a realized
  0.10 on 100 cells allows up to 0.164". The G3 point rule on realized shares needs no inferential citation.

### 8. G1 and G2(a) operating characteristics (§12 / §21 item 1; v6.1 §12 same numbers)
- Claim: binomial OC; G1 = at most 4 of 40 stops per arm, both arms; G2(a) no-go = 3+ of 8 in either arm.
- Source: binomial arithmetic, no literature needed. Recomputed here (V), independent arms at a common p:

| p | P(G1 pass) | P(no-go) 2+ | P(no-go) 3+ | P(G1 and G2(a) GO) |
|---|---|---|---|---|
| 0.05 | 0.906 | 0.111 | 0.012 | 0.896 |
| 0.10 | 0.396 | 0.339 | 0.075 | 0.366 |
| 0.15 | 0.069 | 0.568 | 0.199 | 0.056 |
| 0.25 | 0.000 | 0.865 | 0.540 | 0.000 |

  Mixed arms 0.25 / 0.05: 0.325 (V). Band (c) 2..14 of 16 at rate 0.10 or 0.90: 0.485 under independent cells (inside
  the design's 0.47-0.50; v6.1 said 0.47-0.49, also consistent); at 0.50: 0.999 (>= 0.994, V).
- Verdict: **supported** (all printed numbers match). Wording: "54% power" is an OC probability of the pilot rule, not a
  power of a test; "probability of no-go" is clearer (see 10).

### 9. Bound |d\* - d| <= max(t_GEN, t_P+) on realized shares (§1, §16)
- Claim: with prefix equivalence, D1 and D2, the at-cap and unstopped differences differ by at most the larger realized
  stop share.
- Source: internal lemma (ST b113). Check here: stops set Q to 0 only on stopped cells, so each arm's share falls by a
  value in [0, t_a]; the difference therefore moves by at most max(t_GEN, t_P+) (V, elementary). Related literature
  for worst/best bounds without a missing-at-random claim: Horowitz JL, Manski CF. Nonparametric analysis of randomized
  experiments with missing covariate and outcome data. *JASA* 2000;95(449):77-84. doi:10.1080/01621459.2000.10473902.
- Verdict: **partly**: the bound is correct and needs no external source; Horowitz-Manski supports the general bounding
  approach only, not this lemma. Cite the lemma as the study's own.

### 10. Worst/best bound tables for administrative missing, "No MAR claim" (§17)
- Sources: Horowitz and Manski 2000 (above; worst-case bounds, R from abstract and title). MAR term: Rubin DB.
  Inference and missing data. *Biometrika* 1976;63(3):581-592. doi:10.1093/biomet/63.3.581.
- Verdict: **supported** (standard approach and terminology).
- Suggested text: "administrative missing cells are handled by worst- and best-case bounds (Horowitz and Manski 2000);
  no missing-at-random assumption (Rubin 1976) is made".

### 11. Precision grid / P(L > 0) as planning probability; "an interval containing 0 does not show ineffectiveness";
### "no equivalence test" (§16, b98 part 2 §2)
- Sources: Altman DG, Bland JM. Absence of evidence is not evidence of absence. *BMJ* 1995;311(7003):485.
  doi:10.1136/bmj.311.7003.485. Hoenig JM, Heisey DM. The abuse of power. *Am Stat* 2001;55(1):19-24.
  doi:10.1198/000313001300339897 (against post hoc "observed power"; b98 already avoids it).
- Verdict: **supported** (metadata V; claims are the papers' titles/theses, pages U).
- Suggested text: "an interval that includes 0 is not evidence of no effect (Altman and Bland 1995)".

### 12. Extension blocks and block funding (§13-15): any group-sequential logic?
- Finding: extension and block starts depend on money and the sealed order only ("A script that sees no Q value"), and
  the extension is supplementary, never promoted. There is no interim look at Q, so no alpha-spending or group-sequential
  source applies.
- Verdict: **supported without citation**; citing a group-sequential method would misdescribe the design. If the owner
  ever lets an extension start depend on Q, a sequential method and its source become necessary.

### Not covered: clustering (§18, §23a OWED)
- The owner's yes/no is owed; no method is named, so nothing can be cited yet. Note for H1: methods 8/10 and McNemar
  assume independent pairs; a clustered analysis needs its own method and source chosen before H1.

## Suggested register rows (for the research session to add; this file edits no register)

| Key | Reference | DOI | Use |
|---|---|---|---|
| Newcombe1998 | Stat Med 17:2635-2650 | 10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C | primary interval, m10/m8 |
| Wilson1927 | JASA 22:209-212 | 10.1080/01621459.1927.10502953 | score limits |
| McNemar1947 | Psychometrika 12:153-157 | 10.1007/BF02295996 | paired test |
| Fagerland2013 | BMC Med Res Methodol 13:91 | 10.1186/1471-2288-13-91 | exact conditional is conservative; mid-p |
| Fagerland2014 | Stat Med 33:2850-2875 | 10.1002/sim.6148 | review of paired methods (R; which two closed-form intervals it recommends for the difference is U, body not read) |
| ClopperPearson1934 | Biometrika 26:404-413 | 10.1093/biomet/26.4.404 | exact binomial limit |
| Brown2001 | Stat Sci 16:101-133 | 10.1214/ss/1009213286 | CP conservativeness |
| HorowitzManski2000 | JASA 95:77-84 | 10.1080/01621459.2000.10473902 | worst/best bounds |
| Rubin1976 | Biometrika 63:581-592 | 10.1093/biomet/63.3.581 | MAR term |
| AltmanBland1995 | BMJ 311:485 | 10.1136/bmj.311.7003.485 | CI containing 0 |
| HoenigHeisey2001 | Am Stat 55:19-24 | 10.1198/000313001300339897 | no observed power |

## Actions for the v6.2 writer
1. §16: fix "one-sided 95% ... up to 0.176" to "one-sided 95% ... up to 0.164" (or keep 0.176 and say one-sided 97.5%);
   the §25 Guards row's grep for "Clopper-Pearson" is unaffected.
2. §16/§18: cite McNemar 1947 with Fagerland 2013 for the exact conditional form; attribute coverage caveat numbers to b98.
3. §1/§16: present the d\* bound as the study's own lemma (ST b113); Horowitz-Manski only for §17 bound tables.
4. §12: call 0.540 at p = 0.25 a no-go probability, not "power".
