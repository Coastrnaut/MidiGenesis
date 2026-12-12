# Contract: docs check of the CLI runbook (MG-1224)

`cmake -DEVIDENCE=<mg_evidence> -DREPO_CHECK=<mg_repo_check> -DRUNBOOK=<file> -P runbook.cmake`
`cmake -DEVIDENCE=... -DREPO_CHECK=... -DSRC=<tests/evidence/cli_backend> -DSELF_TEST=ON -P runbook.cmake`

- Pass: `cli-runbook: OK commands=N`.
- Fail: `DEFECT line <n>: <reason>` lines, then a fatal error.
- Self-test: the planted runbooks each fail with their reason; ok.md passes; prints `cli-runbook self-test: OK`.

Rules: lines inside ``` fences only; `\` continuations joined; `mg_evidence <command words> [--opt ...]`: longest
command name from `--help` that prefixes the words, each `--opt` in that command's usage line or `--json`;
`mg_repo_check <check> [--opt ...]`: `<check>` on the `subcommands:` line of `--help`, each `--opt` in `--help`; a line starting `claude ` fails; zero
checked lines fails.
