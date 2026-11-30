# Contract: `midigenesis/generators/melody_search.h` (namespace `mg::gen::search`)

| Function | Contract |
|---|---|
| `bool satisfies(const MelodyProblem&, const std::vector<int>&)` | true iff one pitch per slot, each in its `allowed`, every neighbour pair obeys `maxLeap`, `stepIn`, `stepOut` |
| `bool feasible(const MelodyProblem&)` | true iff at least one satisfying line exists (backward reachability) |
| `long double countSolutions(const MelodyProblem&)` | exact number of satisfying lines (long double) |
| `Result<std::vector<int>> solveMinCost(problem, rng, noise)` | a satisfying line minimising sum of abs intervals + noise; failure if infeasible |
| `Result<std::vector<int>> solveForwardChecking(problem, options, rng)` | satisfying line also obeying gap-fill and repeat rules, or `search.infeasible` / `search.budget_exhausted` |
| `Result<std::vector<int>> solveBidirectional(problem, rng)` | satisfying line via meet-in-the-middle |
| `Result<std::vector<int>> solveBeam(problem, beamWidth, rng)` | satisfying line via reachability-aware beam search |
| `Result<std::vector<int>> sampleUniform(problem, rng)` | uniform sample among satisfying lines |
| `Result<std::vector<int>> solveIntervalBudget(problem, lo, hi, rng)` | satisfying line whose total abs motion is in [lo, hi] |
| `std::vector<Note> realize(problem, pitches)` | notes at slot onsets/durations/velocities |
| `void registerConstrainedSearchStrategies(GeneratorRegistry&)` | appends the seven MG-222 strategies |

Catalog IDs (category `search`, role lead, version 1): `search_dp_smooth`, `search_forward_check`,
`search_bidirectional_phrase`, `search_cadence_target`, `search_exact_endpoint`,
`search_interval_budget`, `search_rhythm_conditioned`.
