# Contract: engine rule report (MG-2128)

Header `midigenesis/generators/engine_rules.h` (Qt-free, namespace `mg::gen`):

- `std::vector<EngineRule> engineRules(const StrategyInfo& info, const StrategyInput& in)`: the rules in the data-model
  order. Pitched = role not Drums or Percussion (the input's role). `register` guaranteed iff pitched and
  `in.high - in.low >= 11`.
- `RuleReport measureRules(const StrategyInfo& info, const StrategyInput& in, const std::vector<Note>& notes)`:
  - span: checked = notes; violation when start < barTick(startBar), start >= barTick(startBar + bars) or end > that end.
  - positive_duration: checked = notes; violation when duration < 1.
  - velocity_range: checked = notes; violation outside 1..127.
  - register: checked = notes; violation outside [low, high].
  - scale: checked = notes when the key's scale is known; violation when not in scale.
  - strong_beat_chord_tone: checked = notes on a strong beat with a chord sounding; violation when not a chord tone.
  - no_unison_overlap: checked = notes; violation when the note starts before the end of an earlier-starting (or same
    start, earlier in order) note of the same pitch.
- `Result<RuleReport> renderRuleReport(const GeneratorRegistry&, const std::string& id, const StrategyInput&,
  const RandomStream&)`: registry refusals returned unchanged.
- `Status validateRuleReport(const RuleReport&)`: `rules.no_rules`, `rules.unlabelled` (a rule with an empty id or no
  level), `rules.unmeasured` (any rule, guaranteed or not, without its measurement), `rules.bad_rate` (rate differs
  from violations / checked).
- `std::string formatRuleReport(const RuleReport&)`: one line per rule: `<id> <hard|soft> <guaranteed|not guaranteed>
  <violations>/<checked> (<rate %.3f>)`.
