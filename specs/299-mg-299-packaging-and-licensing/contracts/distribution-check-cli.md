# Contract: `scripts/distribution_check.py`

```text
python -I scripts/distribution_check.py [--root DIR] [--manifest PACKAGE_MANIFEST.json | --package DIR]
                                        [--sbom SBOM.spdx.json] [--report OUT.json]
```

- `--root`: repository root (default: this checkout); reads `docs/licenses/{distribution-claims.json,
  dependencies.json, THIRD_PARTY_NOTICES.md, packaging-review.md}`.
- `--manifest`: `midigenesis.package-manifest` v1 JSON from `check_package.py --manifest`.
- `--package`: installed package tree (hashed in place) as an alternative to `--manifest`.
- `--sbom`: SPDX 2.3 JSON; requires `--manifest` or `--package`.
- `--report`: writes `midigenesis.distribution-report` v1 (claim counts by status, open decisions, problems).

Output: one `FAIL: <message>` line per problem, then a summary line
`claims: N (verified a, not-shipped b, open-owner-decision c, pending-human-validation d); package files: M;
problems: P`, followed by `OPEN OWNER DECISIONS:` lines.

Exit codes: 0 no problems (open owner decisions and pending human validation are reported, not failures —
they are classified claims); 1 one or more problems; 2 unreadable input / usage error.

Never accesses the network; never reads files outside `--root`, `--manifest`, `--package`, `--sbom`.
