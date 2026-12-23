# Contract: MG-2383 bounded oracle and Markov distinctness (library, Qt-free)

`mg::gen::search` (melody_search.h):
- `std::vector<MelodyProblem> boundedOracleSpace()` returns the 2,064 problems of research R2 in data-model order.
- `bool oracleSatisfies(const MelodyProblem&, const std::vector<int>& pitches)`: length equals cells, each pitch in its
  cell's allowed set, neighbour rules of research R1.
- `std::optional<std::vector<int>> oracleSolve(const MelodyProblem&)`: the first satisfying line by exhaustive
  enumeration, nullopt when none.

`mg::gen` (generators.h):
- `struct MarkovSetReport { struct Shared { size_t corpus, expectation; }; struct Copy { size_t walk, corpus, walkStart,
  corpusStart; }; struct WalkHeld { size_t walk, expectation; }; std::vector<Shared> shared; std::vector<Copy> copies;
  std::vector<WalkHeld> walkHeld; bool clean() const; };`
- `Result<MarkovSetReport> markovSetDistinctness(const std::vector<TrainingSequence>& corpus, const
  std::vector<std::vector<int>>& walks, const std::vector<std::vector<int>>& expectation, int window = 8)`; error
  `markov.bad_window` when window < 2. Lists are ordered by their first index, then the second.

No existing declaration changes; existing outputs are byte-identical.
