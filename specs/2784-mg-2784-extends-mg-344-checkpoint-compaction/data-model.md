# Data model: MG-2784

No stored record changes. New in-memory values:

- **CloseCompaction**: `outcome` (done | deferred | not_applicable), `sidecarsRemoved` (bool), `foldedFrames` (int),
  `message` (one fixed sentence, no path).
- **SqliteDiagnostics.readOnlyFallback** (bool) and `fallbackNotice` (fixed sentence) on a store opened through the
  fallback.
- **SqliteOptions.simulateMissingSidecarFailureForTest** (bool, default false; read-only opens only).

State: open (write-ahead) → closeCompacted → closed (rollback journal on disk) → next writable open → write-ahead again.
