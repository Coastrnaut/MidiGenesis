# Contract: `midigenesis/generators/phrase_architecture.h` (namespace `mg::gen::phrase`)

| Function | Contract |
|---|---|
| `Result<PhrasePlan> makePlan(Structure, int unitBars)` | unitBars 1..4 else `phrase.bad_param`; deterministic table (spec clarifications) |
| `const std::vector<Structure>& allStructures()` | the eight structures in catalog order |
| `std::string structureId(Structure)` | catalog suffix (`sentence`, `contrasting_period`, ...) |
| `Result<std::vector<Note>> realize(const PhrasePlan&, const StrategyInput&, int startBar, RandomStream&)` | one plan instance from `startBar`; cadences and material relations per FR-003/FR-004; `phrase.infeasible` without tonic/dominant in register |
| `void registerPhraseArchitectureStrategies(GeneratorRegistry&)` | appends 8 `phrase_*` strategies, parameter `unit_bars` [1, 4] default 2 |

Plan totals for unit size u: sentence 4u, contrasting period 4u, compound period 8u, rounded 3u,
sequence-to-cadence 4u, antecedent expansion 5u, elision 4u - 1, truncation 4u - 1.
