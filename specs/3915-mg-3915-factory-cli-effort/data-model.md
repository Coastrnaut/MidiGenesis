# Data Model: MG-3915

- **CliOptionalSupport** (Qt-free): `maxTurns` (unchanged, never set from the listing), `effort` (the listing offers
  `--effort`), `effortLevels` (listed known levels, help order).
- **CliProgram**: adds `helpRead` (`--help` exited 0 with some text).
- **Cell record** `mg.claude_cli.cell_record/1`: adds `effort` (string; the level passed, "" when effort_control is not
  "passed"). `effort_control` keeps its three values. In factory records it sits at `send_identity.cell`.
- The plan (`run.json`), its hash and every request hash are unchanged.
