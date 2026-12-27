# Research: MG-2415

- R1 What to compare. Decision: the same MG-270 figures on the reference set, plus intra- and inter-set mean pairwise distances (the intra/inter-set comparison of Yang and Lerch 2020, already cited in the header of `src/analysis/diversity.cpp` but not computed). Rationale: one rule for both sets makes the difference meaningful. Alternative: a single "more/less varied" verdict (rejected: a judgement; the report only describes).
- R2 Surface. Decision: the core report only. Rationale: there is no batch diversity command; a new command would be a new capability.
- R3 Identity. Decision: the block runs after every MG-270 value is set and writes only the new member.
- R4 CHART: not involved; batch diversity is no song metric.
- R5 Fixture and hand computation (SC-001). Units of one step (`unitSteps` 1), evenly spaced quarter notes, so every unit is
  (interval, rhythm 0) and a song's unit set is the set of its intervals after the first. Batch: B1 {1,2,3}, B2 {1,2,3}
  (copy of B1), B3 {4,5,6}, B4 {7,8,9}. References (provenance `original`): R1 {1,2,3,4}, R2 {3,4,5,6}, R3 {7,8}, R4 {10,11}.
  Distance = 1 - Jaccard.
  - Inside the batch: B1-B2 0, every other pair 1. Duplicate rate 1/4 = 0.25; nearest B1 0, B2 0, B3 1, B4 1: mean 0.5, minimum 0;
    mean over the 6 pairs 5/6.
  - Inside the references: R1-R2 1 - 2/6 = 2/3, every other pair 1. No pair reaches 0.8 similarity: duplicate rate 0;
    nearest R1 2/3, R2 2/3, R3 1, R4 1: mean 5/6, minimum 2/3; mean over the 6 pairs (2/3 + 5)/6 = 17/18.
  - Between the sets (16 pairs): B1 and B2 each R1 1/4, R2 5/6, R3 1, R4 1 (sum 37/12); B3 R1 5/6, R2 1/4, R3 1, R4 1 (37/12);
    B4 R1 1, R2 1, R3 1/3, R4 1 (40/12). Mean (3 x 37 + 40)/12/16 = 151/192.
  - Differences batch minus reference: duplicate rate +0.25, mean nearest 0.5 - 5/6 = -1/3, mean pairwise 5/6 - 17/18 = -1/9.
  - MG-270 values on the same fixture (pinned by hand, mode `unchanged`): nearest reference B1 R1 0.25, B2 R1 0.25, B3 R2 0.25,
    B4 R3 1/3; coverage (k 1) 3/4 (R1, R2, R3 covered; R4's radius is 1 and no batch song is nearer than 1).
