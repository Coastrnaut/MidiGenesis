# Research: E47 (MG-803)

- **Decision**: call `studio critique counterfactual` once per song with every class, size and arm.
  **Rationale**: the MG-748 harness already plants, scores and summarises per pair with labels from construction; one
  call per song keeps the attempt log small (24 calls). **Alternatives**: `lab plant` plus `critique` per pair (288 x 2
  calls, duplicates the harness's scoring rules).
- **Decision**: exact random-locator expectation (D1). **Rationale**: permutation estimates converge to it; the exact
  value removes Monte Carlo noise. **Alternatives**: 1,000 permutations over bars (the entry's wording), kept as the
  declared deviation's reference.
- **Decision**: MDE by the Wilcoxon asymptotic relative efficiency 3/pi. **Rationale**: the entry quotes about 0.55
  SD at n = 24; the formula gives 0.52 and adapts to the achieved n. **Alternatives**: simulation (slow, adds noise).
- **Decision**: per-class exact binomial p against the class's mean baseline as the BH family members.
  **Rationale**: the entry names exact_binomial and bh_fdr; descriptive secondaries without a natural null carry no p.
