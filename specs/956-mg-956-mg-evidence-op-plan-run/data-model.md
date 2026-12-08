# Data Model: `mg_evidence op` (MG-956)

## Session (`<sessions>/<name>/`, default sessions `<root>/out/r6-operator`, default root `{repo}`)

| File | Writer | Content |
|---|---|---|
| transcript.jsonl | MG-957 | hash-chained records |
| chain-head.txt | MG-957 | last sha256, no line end |
| session.json | op plan / first op studio | `{"bin", "root", "entry"}` or `{"bin", "program", "root"}`, indent 2, sorted, no line end |
| plan.json | op plan | canonical plan (compact ASCII, sorted) |
| catalog.json | first studio call | catalog `result`, Spaced form, no line end |
| scratch/ | children | working folder of every child |
| blobs/, inputs.jsonl, scratch-state.json, rejected.jsonl | MG-957 | replay sidecars |

Name rule `^[A-Za-z0-9._-]{1,64}$`; a session exists when transcript.jsonl is a file.

## Template table

| id | argv |
|---|---|
| catalog | `{bin}/{program}` studio --help --json |
| version | `{bin}/{program}` --version --json |
| studio | `{bin}/{program}` studio `{words}` `{options}` --json |
| runner-dry-run | `{python}` -I `{repo}/scripts/experiments/run_experiment.py` `{entry}` --dry-run --dev-bin `{bin}` --out `{scratch}/plan` --root `{root}` `{clock}` |
| runner | `{python}` -I `{repo}/scripts/experiments/run_experiment.py` `{entry}` `{build}` --out `{scratch}/run` --root `{root}` `{clock}` |

`{words}`, `{options}`, `{build}`, `{clock}` splice lists; other placeholders substitute strings.

## Anchors (order)

`{scratch}`, `{bin}` (when known), `{sessions}`, `{root}`, `{repo}`, `{home}`; `{python}` for the interpreter.

## Plan (schema mg.r6.operator.plan/0)

entry, runner_exit, runner_argv (anchored), steps [{step, program, config, argv, expected_exit}], binaries {program:
build record}.

## Operator document (schema mg.r6.operator/0)

`{"schema", "verb", "ok": true, "result"}` or `{"schema", "verb", "ok": false, "error": {"code", "message"}}`.
