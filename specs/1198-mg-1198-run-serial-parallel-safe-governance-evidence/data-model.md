# Data Model: MG-1198

- **Converted test**: name; old property (RUN_SERIAL TRUE); new lock (name or `none`); reason. Eight rows (spec table).
- **Kept-serial test**: name; reason (source-tree git status). Two rows.
- **Lock**: `mg709-multiplicity-evidence` (3 holders), `windows-credential-store` (2 holders), `qt-offscreen` (MG-1197 holders + release.offline_pre_acceptance).
- **Listing**: `ctest --show-only=json-v1` JSON; per test: name, properties[] (RUN_SERIAL, RESOURCE_LOCK...).
- Rule: a converted test passes the check when RUN_SERIAL is true (allowed fallback) or its expected lock is in RESOURCE_LOCK (`none` needs nothing); a converted test missing from the listing is a failure only when the build registers it on this platform (Qt/Python guarded tests may be absent: reported as skipped).
