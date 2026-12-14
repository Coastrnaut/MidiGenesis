# Research: MG-3588

## R1 Usage readings
- Decision: person-entered 5-hour and weekly percentages in the preview, valid at most 10 minutes and invalid after any
  send; checked again at launch; source label `entered` and age shown (Codex ruling 9ede3ea1b item 1).
- Rationale: a headless `claude -p` run reports token counts per call but not the subscription percentages; Codex
  03fe6f938 requires a stop on unknown usage, so the studio must not guess.
- Alternatives: parse token counts into a percentage (rejected: the plan limits are not published as token counts);
  read Claude Code's local state (rejected: may touch stored credentials, forbidden by the amendment).

## R2 Call budget (revised by Codex ruling 9ede3ea1b item 2)
- Decision: the 24 is a proof-run policy. A durable append-only proof budget in the per-user studio data folder, split
  D 4, B 6, E 4, C 10, written before each start, never reset. Normal studio use has no default cap: the percentage
  limits plus an optional personal cap.
- Rationale: a product default of 24 would cap every user for a proof rule; a settings counter could be reset and
  replenish the budget.
- Alternatives: studio-wide resettable counter with default 24 (rejected by Codex), per project (rejected).

## R3 Where the factory fence lifts
- Decision: add `ProviderEntryPoint::StudioClaudeCli` and accept it beside `ExperimentCli` and `Test`; keep
  `factory.cli_entry` for every other entry.
- Rationale: the narrowest change that satisfies the amendment; the existing studio Claude/local entries stay
  byte-identical (FR-013).

## R4 `--bare`
- Decision: the provider checks the built argument list and refuses `--bare` with `cli.flag_forbidden` before start.
- Rationale: the isolation flag list never contains it today, but a guard makes the rule testable.

## R5 Raw reply storage
- Decision: raw reply text kept in the project's provider folder, excluded from the portable archive by default, as the
  Round 3 rule for transcripts; records hold hashes only.

## R6 Guard order
- Decision: consent → API-key preflight → `--bare` → size → proof budget → personal cap → usage (unknown/stale, weekly stop, 5-hour pause) →
  preview → Send. Each refusal before the start leaves the counter unchanged.
