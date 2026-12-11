# Handoff to RP-190 (design v6.5 text owner): the ST 0.005 literal (RP-201 finding)

From the RP-201 ST re-run, 2026-12-10 EST. Evidence: `docs/lab/research-review-audit/rp-201/st-dstar-rerun.md` and
`st_dstar_exact_output.txt` (sha256 ef395dc7...e51). No design file is edited by RP-201.

**Finding.** Design v6.5 §25 Guards requires "abs(dstar_ST - dstar_r12) <= 0.005 on each of the 120 b103 scenarios".
An exact (integration) ST re-run meets it on 117/120 rows; the 3 misses (0.00516-0.00535) are b103's Monte Carlo error
(b103 SE per row 0.0021-0.0029; z 2.08-2.40; root mean square z over 120 rows 0.96). A per-row 0.005 tolerance is about
2 SE, so several misses are expected by chance whatever the ST method; the literal tests b103's seed, not the method.
The substantive checks pass: lemma 120/120 exact; G1 rows max |d* - d| = 0.04451 <= 0.046.

**Proposed literal (pick one; research default first).**
1. "abs(dstar_ST - dstar_r12) <= max(0.005, 3 x SE_r12) on each of the 120 b103 scenarios, SE_r12 = b103's Monte Carlo
   standard error at n = 60,000 as computed by ST; and the lemma |d* - d| <= max(t_GEN, t_P+) holds on 120/120 rows."
   (Met now: 120/120, max z 2.40.)
2. Keep 0.005 but require b103 re-run at n >= 600,000 pairs per row (SE about 0.0008), then compare. Costs a new b103
   output file and its hash in H1 inputs.

Until RP-190 rules, B1 item 2 stays OPEN in `b1-closure.md`.
