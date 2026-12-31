# Contract: the answer of `midigenesis mgl validate PLAN --lint --json`

| Field | Before | Now |
|---|---|---|
| `ok` | true when the lint rules find no error | true when neither the lint rules nor the plan check find an error |
| `errors` | errors of the lint rules | errors of both, each once |
| `findings` | findings of the lint rules | the same, then each error of the plan check that is not listed yet |
| `warnings`, `rulesRun`, `rulesSkipped`, `validation`, `validationOk`, `flags` | | unchanged |

A finding from the plan check has the check's code as `rule`, `severity` `error`, its `line`, `column`, `path`, `message`, `hint` and, when
known, `place`; `track`, `section` and `theme` are empty. "Listed" means: the same code at the same line and column. The list holds at most
100 findings and the note `lint.too_many_findings`. The check itself gives at most 100 messages and the closing line
`mgl.too_many_diagnostics`; `errors` counts what it gives. The closing line has severity `error` when the whole list had an error, else
`warning`; then `ok` stays true. The same holds for `mgl validate --json` and the MCP tool `mgl.validate`.

Exit codes are unchanged: 0, 4 (the plan can't be read; no JSON answer is printed), 5, 6.

The MCP tool `mgl.lint` gives the same `ok`, `errors` and findings for the same plan.
