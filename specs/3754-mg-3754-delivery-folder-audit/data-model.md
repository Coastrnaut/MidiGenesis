# Data Model: MG-3754

- **ManifestEntry**: `file` (relative, `/` separators, no `..`, not absolute), `sha256` ("64 lowercase hex digits"),
  `tracks` (optional list of names), `programs` (optional list, "0..127 or - for none", same length as tracks), `line`.
- **Finding**: `kind` in {missing, sha_mismatch, tracks_mismatch, programs_mismatch, extra}, `file`, `detail`.
- **AuditResult**: `files` (listed count), findings in the order missing, then the other per-file kinds in manifest
  order, then extra by path; counts per kind.
