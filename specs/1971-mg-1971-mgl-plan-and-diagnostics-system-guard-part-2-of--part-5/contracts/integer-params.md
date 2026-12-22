# Contract: whole-number parameters (MG-1971)

| Path | Whole-number param, value 2.7 | Rounded-down param, value 2.7 |
|---|---|---|
| track PARAM (text, JSON) | error mgl.sem.param_integer "must be a whole number", hint "use 2 or 3" | warning mgl.sem.param_truncated "is played as 2" |
| section PARAM | error mgl.sem.param_integer | warning mgl.sem.param_truncated |
| CLI generate --param, MCP generator tools | refused params.integer | as today |

Audit: every unmarked parameter with a range of at least 1 is probed at three k against k+0.5; identical notes on all three
= suspect; suspects must be marked or allow-listed (tests/mgl/integer_param_fraction_allow.txt). Test: `mgl.integer_param_fraction`.
