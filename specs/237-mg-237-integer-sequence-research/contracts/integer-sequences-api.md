# Contract: `midigenesis/generators/integer_sequences.h` (namespace `mg::gen::intseq`)

```cpp
inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;  // high - low
std::vector<int> primeGaps(int count);                                        // A001223
int golomb(int n);                                                            // A001462, n >= 1
std::pair<std::int64_t, std::int64_t> vanDerCorput(std::int64_t n, int base);  // numerator, denominator
std::int64_t beattySqrt2(std::int64_t n);                                     // A001951
std::int64_t beattyPhi(std::int64_t n);                                       // A000201
std::int64_t sternDiatomic(std::int64_t n);                                   // A002487
int rudinShapiro(std::int64_t n);                                             // A020985
Result<std::vector<Note>> integerSequenceStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerIntegerSequenceStrategies(GeneratorRegistry& r);
```

Strategies (category `sequence`, role Lead; no parameters; version 1): `is_prime_gap_rhythm`, `is_golomb_staircase`,
`is_vdc_fill`, `is_beatty_hocket`, `is_stern_brocot_polyrhythm`, `is_rudin_shapiro_walk`.

Errors: `integer_sequence.infeasible` (bars < 2, high - low < 12), `integer_sequence.unknown_strategy`.
A-numbers identify sequences only; no OEIS data is bundled (CC BY-SA 4.0, register S064).
