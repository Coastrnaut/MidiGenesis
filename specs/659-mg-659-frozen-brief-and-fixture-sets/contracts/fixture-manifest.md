# Contract: tests/fixtures/r6/manifest.json (MG-659, R6-004)

UTF-8 JSON, LF, 2-space indent, keys in the order below, trailing LF. Written by
`python -I tests/r6/fixture_manifest/check_fixture_manifest.py --write-manifest`; verified by `--all`.

| Key | Value |
|---|---|
| `schema` | `"midigenesis.r6.fixture_manifest.v1"` |
| `feature` / `r6_id` | `"MG-659"` / `"R6-004"` |
| `authorship` | `{author: "Claude Code agent session", model_id: "claude-opus-5-5", date: "2026-12-04", kind: "llm_written_plans", statement}`; every entry that uses the set says it is LLM-written |
| `seed_family` | `20261203` |
| `run_seeds` | `[20261203 .. 20261212]` (20261203 + k, k = 0..9) |
| `bootstrap_seed` | `20261203` |
| `draw` | `{script: "tests/r6/fixture_manifest/draw_targets.py", seed: 20261203}` |
| `briefs` | 24 objects `{id, genre, level, stated}` |
| `files` | objects `{path, sha256, bytes}` sorted by path, paths relative to tests/fixtures/r6/: every file under main/ plus `brief-targets.schema.json` and `holdout/sealed.sha256` |
| `holdout_seal` | `{path: "holdout/sealed.sha256", sha256, set_sha256, counts: {briefs: 30, sidecars: 30, songs: 12}}` |
| `set_sha256` | sha256 of the `files` lines `<sha256>  <path>` sorted by path, joined with LF (no trailing LF) |

## Registered-run key (for R6-002 and later features)

A result manifest records `fixture_set_sha256` = the manifest's `set_sha256` (and may record
`fixture_manifest_sha256` = sha256 of manifest.json bytes). `governance.r6_fixture_manifest` fails when a recorded
value differs from the current one and no `deviations.md` in that folder or its parent names the current hash.

## Check output

Success prints `fixture manifest: OK (<n> files, set <hash>, <r> recorded runs compared)` and exits 0; any failure
prints one `error:` line per finding and exits 1. `--self-test` prints `self-test: <k> planted defects refused`.
