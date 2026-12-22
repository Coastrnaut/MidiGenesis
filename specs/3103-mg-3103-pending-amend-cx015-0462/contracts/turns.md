# Contract: full turn lists (MG-3103)

- `std::vector<std::string> bench::turnRecordDefects(const Cell&)`: one line per broken rule of data-model.md, e.g.
  `cell D1 Q001 seed 7 turn 1: 1 diagnostics listed, 3 counted`; empty for a cell without turns or with full turns.
- `bench::reportFromJson(j)`: as before, plus `bench.turns_incomplete` (message: the first defect) when any cell has a
  defect. `bench.bad_report` keeps its meaning.
- Cell records written by model arms: `diagnostics` holds every error of the turn; JSON shape unchanged.
- Test `core.bench_turns_full_diagnostics` passes on `bench_turns_full_check: OK`.
