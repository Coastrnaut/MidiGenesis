# Data model: MG-869 (reduced)

- **Allowlist entry**: path (string; folder ends with `/`, `specs/rp-` is a prefix of research feature folders), kind
  (permanent | temporary), successor (temporary: `MG-866` | `MG-869b` | `MG-869c (port)`), reason (non-empty).
  Validation: unique paths; a permanent file entry must exist (else stale defect).
- **Guarded file**: repository-relative path whose lower-cased name ends in .py/.pyw/.ps1/.psm1/.psd1.
- **Docs hit**: guarded doc path, line, deleted script name.
- **Parity case** (r6-293.json): case name, old/new {exit, defects, defects_digest}.
- **Retired check record**: CTest name, script, verdict (pass|fail), exit, output sha256 (LF text), output path,
  commit (40 hex), script blob (40 hex).
