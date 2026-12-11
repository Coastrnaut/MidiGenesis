# Contract: fake claude (test program `fake_claude_cli` of `mg_core_tests`)

Start: `<mg_core_tests> fake_claude_cli [args...]`.

| Input | Effect |
|---|---|
| `--help` | prints the fixed help text (every flag of the flag table), exit 0 |
| `--version` | prints `0.0.0-fake (Claude Code fake)`, exit 0 |
| `FAKE_CLAUDE_RECORD=<file>` | the record (data-model FakeRecord) is written there before any output |
| `FAKE_CLAUDE_FIXTURE=<file>` | lines replayed to stdout unchanged; missing file: exit 3, message on stderr |
| `FAKE_CLAUDE_MODE` | `replay` (default), `hang`, `silent_hang`, `exit:N`, `slow:D` |

The fake reads all of stdin first (prompt), never opens a network connection, never starts a program, never reads any
file except the fixture.
