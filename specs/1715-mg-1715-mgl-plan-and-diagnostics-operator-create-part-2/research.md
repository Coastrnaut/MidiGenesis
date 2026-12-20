# Research: MG-1715

## R1 - Where the lane lives

- Decision: an option of `studio song create`, not a new command.
- Rationale: the command already runs the offline planner by default; the lane only makes that choice explicit, refuses providers and reports the skipped stages.
- Alternatives: a `studio song offline` command (duplicates the flow and its resume rules).

## R2 - What "no outbound connection" means here

- Decision: the studio CLI has no network code; the lane refuses every provider other than `offline` before anything is saved, and the result states `outbound_connections` 0. The test runs on a project with no consent and no budget, where any provider stage would be refused, and checks that no request was recorded (`calls` 0, no `provider`, plan source offline).
- Alternatives: a socket-level probe (needs platform hooks the Qt-free test cannot use).

## R3 - Output files

- Decision: `--out-dir` writes `song.mid` and `song.mgl` through the CLI's output writer, so the existing rules (folder must exist, outside the project, `--overwrite`) apply. It is refused together with `--out`/`--plan-out` or with `--until` before generate.
- Alternatives: creating the folder (differs from every other CLI output).
