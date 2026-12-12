# CLI contract: mg_evidence kit records (MG-1044)

Envelope `mg.evidence.cli/1`; exits 0, 2 usage, 3 io, 5 findings or validation, 7 refused.

| Command | Result schema | Findings / refusals |
|---|---|---|
| `kit lineage --run-dir DIR` | `mg.kit.lineage/1` (attempts, units, first attempts, retry links) | 5 `evidence.kit.lineage`, 5 `evidence.kit.status_unknown` |
| `kit verify --run-dir DIR` or `--index FILE --root DIR` | `mg.kit.verify/1` (checked count, findings by path: `sha256_mismatch`, `size_mismatch`, `parse_failed`, `missing`, `unlisted`) | 5 on any finding; 7 `evidence.kit.path_escape` |
| `kit sanitize --run-dir DIR --out VIEW` | view + `view.json` | 7 `evidence.kit.view_inside_raw` |
| `kit recover --run-dir DIR` | `mg.kit.recover/1` (incomplete attempts with `stopped_at`) | 7 `evidence.kit.no_overwrite` |
| `kit curate --run-dir DIR --pick FILE --out FILE` | `mg.kit.curated/1` | 7 `evidence.kit.curate_refused` (not ok, not verified, empty reason/rights) |
| `kit replay --run-dir DIR --out DIR2` | `mg.kit.replay/1` (per attempt `equal`/`differs`/`unavailable`, spy counts) | exit 0 with `unavailable` listed |
| `kit fidelity --records DIR --rules FILE --rules-sha256 HEX --manifest FILE --plan FILE --pins FILE [--wire-log FILE] --out FILE` | `mg.kit.fidelity/1` | 5 when any verdict fails; 7 `evidence.kit.rules_hash` / `evidence.kit.rules_invalid` |

Pick file (`mg.kit.pick/1`): `[{attempt_id, reason (1-300), chooser, rights (1-300)}]`.
