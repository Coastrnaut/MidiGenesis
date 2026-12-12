# Result E47 (registered run)

- Entry sha256: `d7283f3534b4b0d0fcb8fb331be942f662257df15e81d0d590ad8fc5b21f98c6`
- Evidence weight: contrast; claim family: C04-R3; moves: C04-R3
- Support predicate: holm_p < 0.05 (family C04-R3, computed in R6-090) and hodges_lehmann_shift > 0 over the 24 song differences
- Outcome: support (support predicate evaluated on the raw p; Holm is applied once in R6-090)
- Primary metric: per-song recall at threshold 0.15 minus the random-locator expectation (24 songs)
- Estimate: 0.102444
- Interval: [0.0674165, 0.144378] (percentile bootstrap over songs (10000, seed 20261203))
- Raw p: 0.000139058 (wilcoxon_signed_rank_exact, one-sided greater)
- MDE at the achieved n: 0.0620996 recall points (d = 0.519 SD of the song differences, SD 0.1196; Wilcoxon ARE 3/pi, 80% power, one-sided alpha 0.05) (n = 24)
- Equivalence margin: not declared (the result is never labelled equivalent)

Back to the paper: "C04-R3 may cite that the deterministic critic locates planted faults above the random-locator rate (song-level shift with interval); per-class recall and persistence are described with intervals as secondaries."

Exclusions: 0 (attempts.jsonl). Deviations: deviations.md.
