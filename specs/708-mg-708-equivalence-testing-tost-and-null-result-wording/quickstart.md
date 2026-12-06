# Quickstart: MG-708

1. `python -I tests/r6/stats/test_tost.py` prints `r6_stats_tost: OK` (enumeration, Fisher z, Newcombe, four labels).
2. `python -I tests/r6/stats/test_null_wording.py` prints `r6_null_wording: OK` (planted result files, runner null
   dry run, freeze margin refusal).
3. `python -I scripts/experiments/evidence.py wording` exits 0 on the committed results.
