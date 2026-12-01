# Data model: MG-468 Role task cards

Derived read models only (nothing stored).

- **TaskAttemptView**: `attempt` (ws::AttemptRecord), `provider` (optional ws::ProviderAttemptRecord via the attempt's journal entry `providerAttempt`).
- **TaskBudgetView**: `callBudget` (task row), `attempts`, `reservedMicros` (sum of attempt reservations), `usageKnownAttempts`, `usageUnknownAttempts`, `inputTokens`/`outputTokens` (sums over known), `costMicros` (optional: only when reported), `currency` (session budget label or empty -> "(currency not recorded)").
- **TaskLastResult**: `present`, `recordHash`, `candidateRevision`, `candidateBranch`, `added`/`removed`/`modified`, `provenance` text, `mock`, `providerProfile`, `model`, `at`.
- **TaskCard**: `task`, `key`, `kind`, `role`, `roleTitle` ("<id> (unknown role)" for non built-in), `assignmentVersion`, `region` text, `regionScope` (TaskRegion), `tracks`, `providerProfile`, `providerText`, `model`, `mock`, `state`, `dispatchIntent`, `lastReason`, `transitions`, `budget`, `lastResult`, `results` (all candidates oldest first).
- **TaskCardSet**: `session`, `cards` (queue order), `forRole(role)`, `text()`.

Model rule: newest linked ledger model; else newest result's model when not mock. `mock` = newest result is mock.
