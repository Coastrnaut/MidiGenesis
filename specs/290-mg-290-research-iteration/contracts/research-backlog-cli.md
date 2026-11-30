# Contract: `scripts/research_backlog.py`

```text
python -I scripts/research_backlog.py check [--file PATH] [--root DIR]
python -I scripts/research_backlog.py extract --before REV [--file PATH]
```

- `check`: validates `docs/research/round2-backlog.json` against the data model, resolves evidence paths and JSON
  pointers, checks source ids against `docs/research/sources.json`, then for each iteration recomputes the
  `after` summaries from the committed benchmark and validity reports and compares them field by field. If
  `git show <before_revision>:<path>` works, `before` summaries are compared too; otherwise prints
  `before-check: skipped (revision not readable)`. Output ends with `research backlog: OK <n> items, <m> iterations`.
  Exit 0 valid, 1 violations (one `ERROR ...` line each), 2 unreadable input. No network.
- `extract`: rewrites only the `benchmark` and `validity` blocks of the last iteration from the reports at `REV`
  (before) and the working tree (after). Never touches items.

# Contract: `planner_forms_check` (Qt-free, CTest `core.planner_inline_forms`)

For every genre profile: the preset form resolves with `gen::formTemplate`; when the form is inline the sections
equal `gen::parseForm(form)`; `ai::planFromConstraints` with that genre succeeds and its section bars sum to the
form's bars (no duration constraint). Named historical templates resolve to their fixed specs. `"intro:0"` fails
with `gen.bad_form`; `"no_such_form"` fails with `gen.unknown_form`. Prints `planner_forms_check: OK <n> presets`.
