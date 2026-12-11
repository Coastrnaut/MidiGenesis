# Handoff: RP-210 (T1 and T2 reports)

## To the research lead (before T6)

- L1. Fill each "ruling ____" in `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md` §3-§5 from the rulings
  file, or confirm the b4 default. Rows: T1-R5 (G1), T1-R9 (G5), T1-R11 (G3), T1-R12 (G2), T2-R4 (T2-1), T2-R5 (T2-2),
  T2-R6 (T2-3), T2-R8 (T2-6), T2-R9 (T2-5), T2-R13 (T2-4), T2-R14 (T2-7, G2), and §5 rows G2 and G5. A ruling that
  differs from the plan is entered as a dated amendment before T6.
- L2. Commit the plan, then write its commit and sha256 in the header of `lanes/t1-t2-reports.md` (task T013).
- L3. Name the RT reviewer (a research agent that wrote neither file).

## To the engineering lead (at T6)

- E1. The T6 release record: path and sha256 of every T1 and T2 run file listed in the report shells (T1.1, T2.1).
- E2. The T2 field map at 8555d5e46 (file:line) for: role loops and their end codes, `budget.tokens` refusals, granted
  cap per request, approved proposals, song completion, plan validity, billed USD, wall time.
- E3. The attempt-folder suffix and, per T2 row, which folder is the cell's last attempt that reached the model.
- E4. Which T1 seed halves completed, and any cut.
