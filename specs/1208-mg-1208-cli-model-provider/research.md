# Research: MG-1208 CLI model provider

## R1 Provider kind
- Decision: ProviderKind::Claude, name `claude-code-cli`.
- Rationale: consentRequired(Claude, remote) holds; validation and privacy layers keyed on kind keep working.
- Alternatives: new kind (touches every switch over ProviderKind across the code base; rejected).

## R2 Factory integration
- Decision: third optional config; layers as for Claude minus account failover/key ring/payload binding.
- Rationale: one factory for every adapter (ADR 0007); the HTTP-only layers have no meaning for a local CLI.

## R3 Billing
- Decision: unpriced admission off for CLI (`billableDestination=false`); budget ledger still counts calls and tokens.
- Rationale: Q3, subscription use is not billed per token; the weekly usage rule is the lane's.

## R4 Preview
- Decision: PayloadPreview{destination "Claude Code CLI on this computer", leavesComputer true, provider
  claude-code-cli, model, decision allowed, empty body, empty URL}.
- Rationale: the body is the command line plus stdin; the record carries the argv hash instead.

## R5 Architecture rule
- Decision: add ClaudeCodeCliProvider to the factory-only patterns; allow src/qt/claude_cli_provider.cpp.
