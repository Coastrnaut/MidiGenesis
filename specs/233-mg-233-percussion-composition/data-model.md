# Data model: MG-233

- **Kit entry**: `name`, `key` (GM percussion key 35..81), `tomHeight` (0 for non-toms; 1 lowest .. 6 highest tom).
- **Hit / note**: start on the step grid (step = beat / 4, beat / 2 in six-beat bars), duration step / 2, key, velocity 1..127; at most one hit per key per step.
- **Phrase**: 2-bar call/response unit; 4-bar fill phrase (2 when bars < 4).
- **Errors**: `percussion.infeasible`, `percussion.unknown_strategy`.