# Contract: effort control (MG-3915)

## Factory refusal

`factory run`, `factory rerun`, `factory interleave` (`midigenesis_ws`), when the arm names an effort:

| Listing | Result |
|---------|--------|
| exit 0, lists `--effort` and the level | sent with `--effort <level>` once |
| lists `--effort`, not the level | refused: `factory.cli_effort_unavailable` "... does not list that level; nothing was sent" |
| no `--effort` | refused: `factory.cli_effort_unavailable` "... does not list --effort; nothing was sent" |
| empty, non-zero exit, no start, time limit | refused: `factory.cli_effort_unavailable` "... --help could not be read; nothing was sent" |

The refusal comes before consent and before any send. `factory interleave` checks the arm of every run that still has a
cell to send before its first position (message "run NAME: ..."), so a refused run means no cell of any run was sent.
An arm without effort is never refused for the listing.
`factory plan` and `--dry-run` start no program.

## Command line

The fixed list of specs/1206-mg-1206-cli-invoker/contracts/command-line.md, with `--effort <level>` after
`--strict-mcp-config` (and the optional MCP and tool flags). The factory sends its system text on standard input
(MG-3719), so a factory list has no `--system-prompt`; where a caller passes one, `--effort <level>` comes before it.

## Record

`effort_control`: passed | not_controlled_by_cli | not_requested; `effort`: the level when passed, else "".

## Environment

`CLAUDE_CODE_EFFORT_LEVEL` is never in the child environment (parent or extra variables).

## Fake

`FAKE_CLAUDE_HELP` unset: help as 2.1.355; `no_effort`; `no_level` (low, medium, high); `empty`; `fail` (exit 3).
