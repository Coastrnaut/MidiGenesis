# Contract: CLI provider and factory

Provider `claude-code-cli`: capabilities {kind Claude, remote, requiresConsent, systemPrompt, no toolUse, no
structuredOutput}. send(): checks in order single-turn (`cli.unsupported_request`), model (`cli.model_invalid`),
consent (`consent.required`), cancel (`cli.cancelled`), then runs; returns parsed response or failure; no retry.
`lastCellRecord()` returns the record JSON of the last started run (null before any).

Factory codes: `factory.adapter_config` (not exactly one of claude/local/claudeCli), `factory.cli_entry` (entry not
experiment_cli/test), `factory.cli_options` (keyRing, accounts or payloadApproval with the CLI),
`factory.consent_missing` (no consent source). Entry point name `experiment_cli`.
