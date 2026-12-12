# Research: Lock override records the real actor

## R1 Detecting an agent session
- Decision: environment markers `MIDIGENESIS_AGENT_SESSION` (product), `CLAUDECODE` (set by Claude Code in the shells
  it starts) and `CODEX_SANDBOX` (set by Codex), non-empty and not `0`.
- Rationale: the markers are inherited by every child process of an agent's shell, so `studio` and `midigenesis_ws`
  launched by an agent see them; a person's own terminal does not set them.
- Alternatives: parent-process inspection (platform specific, fragile); a `--actor` flag (a script could claim the
  person, which PG-02 rules out).

## R2 Detecting a person versus a script
- Decision: standard input is an interactive terminal (`_isatty(_fileno(stdin))` on Windows, `isatty(0)` elsewhere).
- Rationale: pipelines, schedulers and test harnesses run without a terminal on standard input.
- Alternatives: standard output terminal (fails for `--json > file` run by a person).

## R3 Labels and author type
- Decision: `user:lock-override`, `script:lock-override`, `agent-session:lock-override`; author type person for all
  three (the flag is the person's standing permission); badge person / system / unknown provider.
- Rationale: fits the 32-byte author column, keeps old records valid, makes every reader see the real actor.
- Alternatives: author type agent for agent sessions (would break the rule that only a person unlocks and make
  `role` required).

## R4 Combined clear-and-edit commit
- Decision: keep the service rules: lock summary changes only from ActorKind User; a command line needs the override;
  `lock_change` refuses content; restore kinds may carry both for a permitted caller. Add a planted-failure test.
- Rationale: matches AC-1 (refused for non-permitted callers with nothing written; accepted for a permitted person).
