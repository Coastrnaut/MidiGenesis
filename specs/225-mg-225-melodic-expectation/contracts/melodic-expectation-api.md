# Contract: `midigenesis/generators/melodic_expectation.h` (namespace `mg::gen::expect`)

| Function | Contract |
|---|---|
| `ExpectancyBreakdown breakdown(int p2, int p1, int c)` | p2 < 0 means "no p2"; components per spec clarification |
| `double expectancy(int p2, int p1, int c)` | `breakdown(...).total`, in [0, 1], transposition invariant |
| `std::vector<double> lineExpectancy(const std::vector<int>& pitches)` | element 0 is 1.0 (unscored); element i uses pitches i-2, i-1 |
| `void registerMelodicExpectationStrategies(GeneratorRegistry&)` | appends 5 strategies |

Strategies (category `expectation`, role lead, version 1):

| ID | Parameters |
|---|---|
| `expect_implication_realization` | `temperature` [0.05, 0.5] = 0.1 |
| `expect_leap_compensation` | `leap_rate` [0.1, 0.6] = 0.3 |
| `expect_phrase_arch` | `focal_position` [0.4, 0.8] = 0.65 |
| `expect_controlled_surprise` | `surprises` [0, 2] = 1 |
| `expect_repetition_avoidance` | `window` [8, 32] = 32 |
