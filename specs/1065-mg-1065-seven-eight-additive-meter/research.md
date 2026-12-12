# Research: MG-1065

1. **Audit of the existing drum generator in 7/8.** Finding: it fills a 16th grid with 4/4 modulo rules; kicks land at
   sixteenths 0, 4, 8, ... regardless of grouping. Decision: leave it unchanged (pinned outputs) and add a separate unit.
2. **Snare placement.** Decision: last group start. Rationale: in 2+2+3 the long group carries the backbeat; the rule
   generalises to any grouping. Alternative: second group start (rejected: weak on 3+2+2).
3. **Meter check.** Decision: per bar, sum(groups) x unit == ticksPerBar(bar), else refuse. Rationale: AC06 "no
   implicit 4/4 conversion". Alternative: truncate or pad the pattern (rejected: silent conversion).
4. **Randomness.** Decision: none (a fixed pattern unit); variation belongs to recipes.
