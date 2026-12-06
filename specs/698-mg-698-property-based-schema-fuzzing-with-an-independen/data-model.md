# Data model: MG-698

- Report `mg.toolsafety.fuzz` v1: format, version, seed, per_tool, paths [mcp, in_app], tools[{name, path, classes
  {class: {generated, oracle_valid, accepted, false_pass, false_reject}}}], classes_missing[], counts {inputs, false_pass,
  false_reject, disagreements}, disagreements[{tool, path, class, oracle, accepted, input, shrunk}], outcome.
- Oracle self-test file `mg.toolsafety.oracle_selftest` v1: cases[{id, schema, value | text, valid}].
