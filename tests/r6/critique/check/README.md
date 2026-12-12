# Critique check fixtures (MG-747, R6-159)

What this is: hand-written inputs for the critique check tests; mock data only.
How to run it: nothing to run here; the critique check tests read them (run with `ctest --preset
windows-msvc-release`).

Hand-written inputs for `core.r6_commentary_guard`, `cli.r6_critique_check` and `mcp.r6_critique_check`; mock data,
never a model's output.

- `facts.json`: one song in the MG-701 per-song facts shape (two metric facts, two located facts of one metric in two
  sections, two sections).
- `faithful.txt`: three statements, each backed by a fact (outcome `all_supported`).
- `planted.txt`: two supported statements, one planted contradicted number (melody.range_usage 0.80 vs 0.62), one
  invented metric (`groove sparkle`, unsupported) and one taste statement (not checkable): outcome
  `unsupported_present`. `planted.json` is the same text as `{"text": ...}`.
- `golden-check.json`: the expected `result` of `studio critique check --critique planted.txt --facts facts.json`.

Offline, 0 USD.
