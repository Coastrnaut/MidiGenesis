# Contract: `midigenesis mgl` (MG-161)

| Command | Output (stdout) | Exit codes |
|---|---|---|
| `mgl validate PLAN` | `ok PLAN warnings=N notes=N` | 0, 2, 3, 4, 5 |
| `mgl format PLAN [--json] [--out FILE] [--check]` | canonical text/JSON (unless --out/--check) | 0, 2, 3, 4, 5 (check mismatch), 6 |
| `mgl compile PLAN --out FILE.mid [--seed N] [--project F.mgproj] [--base F.mgproj] [--source-map F.json]` | `wrote FILE tracks=N notes=N bars=N seed=N` | 0, 2, 3, 4, 5, 6 |
| `mgl inspect PLAN [--base F.mgproj]` | preview JSON (`ok`, `estimate`, `changes`, `diagnostics`) | 0, 2, 3, 4, 5 |
| `mgl revision PLAN PROJECT` | `r1-<64 hex>` | 0, 2, 3, 4 |
| `mgl patch PLAN PROJECT PATCH (--dry-run \| --out-plan F --out-project F)` | receipt / dry-run JSON | 0, 2, 3, 4, 5 |
| `mgl decompile FILE.mid\|FILE.mgproj [--out F] [--json]` | plan text/JSON + loss report on stderr | 0, 2, 3, 4, 5 |

Diagnostics on stderr: `<file>: <line>:<col>: error <code>: <message>` or `<file>: <path>: ...`. Outputs are atomic; refused
patches and dry runs write nothing. The executable links only `mg_core`.
