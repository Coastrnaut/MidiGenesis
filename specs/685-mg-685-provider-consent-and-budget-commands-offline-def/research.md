# Research: Provider, consent and budget commands (MG-685, R6-063)

Basis: Biderman et al. 2024, arXiv:2405.14782 (reproducible LLM evaluation needs the exact model and configuration
recorded with each result): every provider run therefore states its provider class, name, file hash, request and
response hashes in its result and manifest.

## R1 Where consent lives
- Decision: per-project preference rows of the workspace (scope `studio.consent`, key = consent scope), written through
  the workspace service.
- Rationale: the clarification requires the workspace and forbids a CLI config file; the workspace has no consent
  table; the preference rows exist in both stores (SQLite and memory) and need no migration.
- Alternatives: an event record (needs the store's id generator and a bounded newest-first scan; rejected), a new
  table (schema migration; out of scope), a CLI config file (forbidden).

## R2 What the CLI may call
- Decision: only the in-process fault-injection decorator over the scripted mock and the replay provider.
- Rationale: the studio library is Qt- and network-free; real providers live in the Qt service layer.
- Alternatives: a host-injected provider (optional extension, out of pass).

## R3 Consent for mocks
- Decision: the CLI requires recorded consent for the `mock` and `replay` scopes too.
- Rationale: conservative; scripts exercise the same gate a live provider will pass; makes exit 8 testable offline.
- Alternatives: MG-486 exemption for mocks (would leave the gate untested from the CLI).

## R4 Budget before dispatch
- Decision: reserve the worst case in the MG-485 ledger (one write transaction) before the call; settle after.
- Rationale: existing durable ledger with the never-overspend rule; mock and replay cost 0 USD, tokens still counted.
- Alternatives: the in-memory BudgetedProvider (not durable across CLI invocations; rejected for the CLI).

## R5 Observing connections from outside the process
- Decision: `mg_repo_check offline-probe watch --allow-loopback --expect-exit N -- <command>` (MG-857).
- Rationale: it samples the owner-pid TCP/UDP tables (the data behind `Get-NetTCPConnection -OwningProcess`) every
  5 ms without administrator rights, covers child processes, and is C++ (tests may not launch PowerShell: MG-868 guard).
- Alternatives: PowerShell `Get-NetTCPConnection` after each command (the process has exited by then; forbidden in
  tests/** CMake anyway).

## R6 Malformed reply
- Decision: a reply whose text is not a JSON object is malformed (exit 10, `studio.provider.malformed_reply`).
- Rationale: the studio's provider requests expect structured JSON; the MG-656 malformed fault yields broken JSON text.
