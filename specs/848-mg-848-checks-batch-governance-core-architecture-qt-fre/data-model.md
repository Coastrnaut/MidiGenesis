# Data model: MG-848 (R6-272)

- **Planted case**: name, files written under a root (copied from the repository or synthetic), arguments, expected
  exit code and needles (harness assertions). Written by `--plant DIR` to `DIR/<name>/`; run in a temporary folder by
  `--self-test`.
- **Parity case**: name, old verdict and new verdict, each `{exit, defects, defects_digest}` (digest = first 16 hex of
  sha256 of the sorted defect lines joined by LF). Stored in `tests/repo_check/parity/r6-272.json`.
- **Defect line prefixes** per check: `ARCH`, `ADR` (architecture); `REFUSED` (qt-free-core); `ERROR` (qt-forward-decl,
  workspace-access, accessibility-claims, provider-privacy); `THREAT`, `REGISTER`, `STALE`, `SURFACE`, `ALLOWLIST`
  (threat-model).
