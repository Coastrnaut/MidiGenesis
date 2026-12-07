# Data model: mg_evidence skeleton (MG-906)

## Envelope `mg.evidence.cli/1`
| field | type | rule |
|---|---|---|
| schema | string | always `mg.evidence.cli/1` |
| command | string | the command words joined by a space (`help`, `version`, `canon`, later `registry check` ...) |
| ok | boolean | true when the command did its job (exit 0); a verdict such as `selfcheck_failed` is still ok |
| result | object | present when ok |
| error | object {code, message} | present when not ok; code is `evidence.<class>.<detail>` (usage, io, validation, refused, internal) |

Written in the `pretty` form plus LF.

## Command registration
| field | rule |
|---|---|
| words | one or two words (`canon`, `registry check`) |
| summary | one line |
| schema | output schema id (`mg.evidence.canon/1`, ...) |
| handler | returns {exit code, result or error} |

The help result: `{tool, version, envelope_schema, exit_codes: {"0": "done", "1": "internal", "2": "usage", "3": "io",
"5": "validation", "7": "refused"}, commands: [{name, summary, schema}] sorted by name}`.

## Canonical forms
| form | Python equivalent |
|---|---|
| pretty | `json.dumps(v, indent=2, sort_keys=True) + "\n"` (ASCII escapes) |
| compact | `json.dumps(v, sort_keys=True, separators=(",", ":"), ensure_ascii=False)` |
| compact-ascii | `json.dumps(v, sort_keys=True, separators=(",", ":"))` |

`canon` prints the form; `compact*` forms get no trailing LF (as the Python bytes), `pretty` ends with one LF.
