# Research: repeated options

- Decision: refuse at parse time, before the command reads anything. Rationale: the result cannot depend on files.
  Alternatives: per-command checks (rejected: the very inconsistency the acceptance forbids).
- Decision: a front-door pre-scan of `--name` words for the `midigenesis` commands with hand-written parsers.
  Rationale: one place, no rewrite of eleven small parsers. A value that itself starts with two dashes is already refused
  or misread by those parsers, so the pre-scan adds no new failure. Alternative: move every parser onto the option table
  (rejected: large, unrelated churn).
- Decision: in the studio family, a parameter of list type is the documentation of a repeatable option. Rationale: the
  catalogue is the studio's documented interface (`--help --json`), so it cannot drift. Alternative: a hand list
  (rejected: drifts).
- Found while reading: before this feature `midigenesis` table commands, `midigenesis_ws`, the factory batch runner, the
  studio family, `judge`, `listen`, `revisions` and `lifecycle` kept the last value; `target` and `adherence --findings`
  refused; `adherence --brief/--prompt` kept the last value.
