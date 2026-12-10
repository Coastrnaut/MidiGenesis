# Data Model: MG-1003

## Citation file (`mg.r8.spec_citations/1`)

```json
{"schema": "mg.r8.spec_citations/1", "revision": "<full sha mapped from>",
 "citations": [{"id": "MG-0NN", "commit": "<full sha>", "path": "specs/NNN-...",
                "records": [{"file": "spec.md", "blob": "<git blob id>", "sha256": "<hex>"}]}]}
```

- `citations` sorted by ledger order of ids; `records` sorted by file (byte order); `file` is relative to `path`.
- LF line ends, two-space indentation, trailing newline (byte-stable, FR-008).
- Validation (verify/show): schema exact; each citation needs id, 40-hex commit, path starting `specs/`, non-empty
  records with 64-hex sha256; else usage error (exit 2).

## Audit finding

`SPEC_NO_HISTORY <id> <path>` + `remedial: <id> restore the folder from a reachable commit or record the citation by
hand after review; do not guess`. Features with `spec_path` null are counted, not findings.

## Verify finding codes

`SPEC_UNAVAILABLE <id> <commit>`, `SPEC_UNREACHABLE <id> <commit>`, `SPEC_MISSING <id> <path>/<file>`,
`SPEC_DIGEST <id> <path>/<file>`.

## Reader list (`tests/governance/r8/spec_readers.json`)

```json
{"schema": "mg.r8.spec_readers/1", "complete": false, "complete_after": "MG-1006",
 "readers": [{"path": "tools/ledger/bind.cpp", "class": "operational", "reason": "..."}]}
```

- class in {operational, historical, speckit, fixture}; reason non-empty; path unique; sorted by path.
- `complete` must be false while `complete_after` names an id (the check reports it as `incomplete until MG-1006`).
