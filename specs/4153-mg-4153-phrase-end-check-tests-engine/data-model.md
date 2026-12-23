# Data model: MG-4153 (test only)

- Recorded input: per engine and section index, the StrategyInput the compiler handed the wrapper (startBar, bars, form
  with sectionIndex, sectionCount and cadences {start, end, type, root, targets}).
- End verdict: engine, seed, section, end tick, closed yes/no, reason ("no note in the cadence chord", "pitch class N is
  not a target", "ends at T, not at the end").
