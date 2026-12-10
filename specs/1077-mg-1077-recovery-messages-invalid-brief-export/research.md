# Research: Recovery messages (MG-1077)

## R1 Catalogue shape
- **Decision**: `RecoveryMessage { std::string code, cause, action; FocusTarget focus; }` from
  `recoveryMessage(std::string_view code, const RecoveryFacts& facts)`; `RecoveryFacts` carries optional value, range
  and display name (file or folder name only). Sentences are fixed English templates; values are inserted, paths never.
- **Rationale**: one place for wording; testable completeness; follows MG-394's Qt-free wording rules.
- **Alternatives**: per-route strings (drift between routes, the current problem).

## R2 Write-failure injection
- **Decision**: add `ProductionOptions::failAfterFile` (empty = off), mirroring `BundleOptions::failAfterFile`; on match
  the writer cleans its staging folder and returns `production.io`. The export assistant passes it through its options.
  The window exposes a test setter for the next export's injected file.
- **Rationale**: the only reliable cross-platform write failure; default off keeps output byte-identical.

## R3 Read-only folder
- **Decision**: POSIX: chmod 0555 on the destination parent, restored after; Windows: not run (a deny-write ACL would
  need security APIs in the test; the directory read-only attribute does not stop file creation), recorded as
  "not run: platform cannot simulate a read-only folder without changing security settings".
- **Rationale**: honest result; no system settings changed (owner rule against machine-wide changes).

## R4 One attempt
- **Decision**: `MainWindow::exportAttempts()` increments at each route's single entry (bundle, production, Compose
  page, assistant run); the test asserts +1 per command and that 2 s of event processing after a failure add nothing.

## R5 Status line detail
- **Decision**: visible text "<cause> <action>"; tooltip and accessible description "<cause> <action> (<code>: <full
  message>)"; `qInfo` log line with the same detail.
