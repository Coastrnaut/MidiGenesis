# Contract: control-response report

- `Result<ControlResponseReport> controlResponse(const GeneratorRegistry&, const std::string& id, const StrategyInput&,
  const std::string& param, std::vector<double> values = {}, const std::set<std::string>& declared = {}, std::uint64_t seed = 1)`:
  errors `control.unknown_engine`, `control.unknown_param`, `control.default_failed` (the default setting itself fails).
  Empty `values` = {min, default, max}. Dimensions: pitch, onset, duration, velocity, count.
- `Result<ChordResponsivenessReport> chordResponsiveness(const GeneratorRegistry&, const std::string& id, const StrategyInput&,
  int shift = 5, std::uint64_t seed = 1)`.
- `CounterpointRuleReport counterpointRules(const std::vector<int>& cf, const std::vector<int>& cp, const KeySignature&, const CounterpointOptions&)`.
- `std::vector<std::string> controlResponseLines(const ControlResponseReport&)`: one display line per setting.
