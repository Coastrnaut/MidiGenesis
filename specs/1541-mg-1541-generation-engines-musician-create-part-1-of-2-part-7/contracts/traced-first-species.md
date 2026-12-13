# Contract: traced first species

- `Result<CounterpointTrace> generateFirstSpeciesTraced(const std::vector<int>& cantus, const KeySignature& key, const CounterpointOptions& opt, RandomStream& rng)`:
  errors exactly as `generateFirstSpecies` (`counterpoint.empty`, `counterpoint.infeasible`); `chosen` equals its line.
- Candidate filters in order, each giving the rule of a rejection: not in the key's scale `out-of-scale`; dissonant
  interval `dissonance`; strict edge not perfect `perfect-start` (position 0) or `perfect-end` (last); more than 12
  semitones from the previous pitch `leap`; the first MG-029 pair rule at the new note (`voice-crossing`, `range`,
  `parallel-perfect`, ...) other than the edge rules; drawn but no complete continuation `dead-end`.
- `std::vector<std::string> counterpointTraceLines(const CounterpointTrace& t)`: line 1 "chosen: p0 p1 ..."; line 2
  "rejected: N (showing M)"; then "position i: pitch p after q: rule" (q "-" at position 0).
