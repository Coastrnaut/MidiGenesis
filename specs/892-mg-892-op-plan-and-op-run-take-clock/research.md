# Research: MG-892

- Decision: validate the clock in the wrapper. Rationale: the runner writes `--clock` verbatim without checking it
  (scripts/experiments/run_experiment.py `a.clock or utc_now()`), so the wrapper is the first place that can refuse a
  bad value before any child starts. Alternative: validate in the runner; rejected (changes the runner's exit for every
  caller, outside the scope).
- Decision: the accepted format equals the studio host's (src/cli/studio_core.cpp: whole seconds or `.mmm`, `Z`).
  Rationale: same option, same meaning across `op studio`, `op plan`, `op run`.
- Decision: a `{clock}` splice placeholder in the two runner templates. Rationale: the template table stays the one
  place that lists the runner argv (governance.r6_operator_wrapper_table compares keys with op-cli.md); an empty splice
  keeps the argv unchanged without the option. Alternative: append after `fill`; rejected (argv no longer derivable
  from the table).
- Finding: a pinned clock is also what makes an E93 session replay `replayed` (the smoke test's mismatch is on
  deviations.md, which carries the start time).
