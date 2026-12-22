# Data Model: MG-2119

- mg:section mark: label (string), type (string), bars (int > 0), energy (0..1), tension (0..1, only when declared). Its tick is the
  section's start; startBar = the bar of the tick.
- mg:motif mark: id (string, unique), degrees (int list), durations (tick list, same length as degrees), provenance (string).
- Export report item `key_change`: disposition dropped ("replaced by a later key change in bar N") or changed ("same signature as
  before; written as no change").
- Import warning `import.plan_mark_ignored`: the mark text, its track and its tick.
