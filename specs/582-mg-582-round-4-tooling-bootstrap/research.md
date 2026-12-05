# Research: MG-582 Round 4 tooling bootstrap

No external sources are needed (tooling over repository data). Decisions follow the Round 3 precedent
(activation commit `e637254`, MG-578 audit `scripts/round3_migration_check.py`).

## R1 Who writes the ledger
- **Decision**: An `extend` subcommand in `scripts/ledger.py`; the lead runs it once on main.
- **Rationale**: The lead serializes ledger writes (lead rule); Round 3 appended by hand in one commit, which left only an after-the-fact audit. A command with built-in refusals makes the append reproducible and testable on copies.
- **Alternatives**: committing an already-extended ledger from the worktree (violates the lead rule, conflicts with concurrent records); a separate script (splits ledger logic from its validator).

## R2 Validator in the window between plan activation and extend
- **Decision**: Declared-scope rule: ledger IDs equal the plan prefix of the newest round block's cumulative count.
- **Rationale**: Keeps every existing invariant strict in both states and makes the round block the single declaration of scope (the same signal final reconciliation already uses for Round 3).
- **Alternatives**: activating the plan only after the extend (the binding and MG-582's own spec would have no plan entry); allowing any ledger prefix (would hide a truncated ledger).

## R3 Heading separator
- **Decision**: Normalize the owner's `#### MG-xxx - Title` / `### Phase - Name` to the em dash in the active plan; the owner file stays unchanged; the binding accepts both.
- **Rationale**: Six cumulative parsers (ledger, both migration audits, final reconciliation, binding, tests) use the em dash; changing one file is safer than six parsers. The Round 4 audit proves entry-by-entry equality modulo the separator.
- **Alternatives**: accept both separators everywhere (more regex surface, more places for drift).

## R4 Baseline for "prior records unchanged"
- **Decision**: `round4.baseline_revision` (HEAD at extend, repository ledger must be committed) plus `baseline_records_sha256`; audit reuses Round 3 allowance rules for later legitimate progress.
- **Rationale**: Reproducible from git, robust to the lead's later gate records, and the digest proves the extend started from that committed state.
- **Alternatives**: frozen digest of all 581 records (breaks on the first legitimate re-gate).

## R5 Round 4 real-validation sub-gates
- **Decision**: MG-607 "approved real Claude and local Qwen connect run within the owner spend cap"; MG-608 "owner Narrator checks"; MG-609 "owner visual review of native screenshots".
- **Rationale**: The plan's acceptance texts for these three name owner or real-provider work; all others are automatable. Reversible: the lead may adjust before the extend (manifest and constant change together; the audit checks consistency).

## R6 Round-specific reports
- **Decision**: Owner review title and evidence index per-round table switch on the `round4` declaration; handoff check scoped to the cumulative count of the round its handoff covers.
- **Rationale**: Nothing generated changes when this feature merges (the lead may not touch-free regenerate files this agent may not edit); after the extend the lead regenerates anyway.
