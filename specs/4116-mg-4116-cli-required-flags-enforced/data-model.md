# Data model: MG-4116

- **CliOptionalSupport** (existing, mg::ai): `maxTurns`, `effort`, `effortLevels`; new `helpRead` (bool: a help text was
  read and checked) and `missingRequired` (names of absent required flags, table order), `helpProblem` (why it could not be read),
  `programSha256` (the program file the help was read from; the report counts for no other) and `helpNotAsked` (the caller
  says openly that it asked for no help; only mg_real_run without `--cli-help`).
- **CliProgram** (existing, mg::qt): the program, its version and its `support`. States: not asked yet; confirmed; not
  confirmed. A changed file, or a changed version of a launcher script, puts it back to "not asked yet".
- **Stored help**: the last help read in full, named after the program's SHA-256 and version. Never kept for a stand-in
  without a folder of its own.
- **Tool loop record** (mg_real_run): new `max_turns_control`: `passed` or `enforced_by_parent`.
- **Flag table** (existing, MG-1205): 16 required, 2 optional, 1 forbidden rows; unchanged. Tool-only rows:
  `--mcp-config`, `--allowedTools`.
- **Refusal**: code `cli.flags_missing`; message names each unconfirmed flag in table order, with the reason when the
  help could not be read, and ends "nothing was sent" (contracts/refusal.md).
