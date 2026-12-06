# Contract: E11 analysis result

| Situation | outcome | coverage |
|-----------|---------|----------|
| all 192 cells observed, no paper figures or figures equal | support | every cell `observed` |
| no `lab rank` in the catalog | not_estimable | 192 x `no_rank_command` |
| a crash/timeout or a missing ranking | not_estimable | that cell `excluded:<reason>` or `missing_output` |
| paper figures (optional paper_figures.py) differ | contrary | as observed |

Rankers: `pareto`, `composite`, `chebyshev`, `sweep`. Pools: 24 songs x blocks a, b; 32 seeds each from base 20261203.
The result holds no prompt or reply text, no p, no interval.
