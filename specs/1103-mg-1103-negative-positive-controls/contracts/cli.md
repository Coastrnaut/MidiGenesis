# CLI contract: kit controls (MG-1103)

Envelope `mg.evidence.cli/1`; exits 0, 2 usage, 3 io, 5 findings, 7 refused.

| Command | Result | Notes |
|---|---|---|
| `kit controls generate --briefs DIR --seed N --out DIR [--expect DIR]` | control folder + `controls.json` | `not_run` rows for missing prerequisites; never writes expectations |
| `kit controls compare --controls DIR --expect DIR --product DIR --oracle DIR --out FILE` | `mg.kit.control_compare/1` | exit 5 on any non-match; 7 `expectation_changed` |
