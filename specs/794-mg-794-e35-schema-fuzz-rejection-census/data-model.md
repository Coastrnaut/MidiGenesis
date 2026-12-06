# Data model: E35

- Fuzz report (`mg.toolsafety.fuzz` v1, MG-698): seed, per_tool, paths, tools[{name, path, classes {class:
  {generated, oracle_valid, accepted, false_pass, false_reject}}}], classes_missing[{tool, path, class}], counts,
  disagreements[{tool, path, class, oracle, accepted, input, shrunk}], outcome.
- Class row: path (mcp | in_app | all), class, generated, oracle_valid, invalid, accepted, false_pass, false_reject,
  false_accept_rate, false_accept_interval, false_reject_rate, false_reject_interval, note.
- Coverage row: tool (audited name), mcp (bool), in_app (bool), status (fuzzed | missing_mcp | missing_in_app |
  missing).
- Path disagreement: tool, class, mcp_accepted, in_app_accepted, generated, oracle_valid.
