# Contract: mg_repo_check subcommands of MG-866

All accept `--root DIR` (repository root) and, where registered through the file-list driver, `--files LIST`. Job-protocol
checks also take `--work DIR --round N` (driver-supplied). Exit 0 pass, 1 defects, 2 usage/input error, 3 jobs pending
(job driver only).

| Subcommand | Arguments | Pass line (CTest regex unchanged) | CTest names |
|---|---|---|---|
| `claims-docs` | `readme-status|loopback|engines|spec215` [`--readme --ledger --policy --guide --generators --spec --amendment --constants`] ; `evidence --out FILE` | `<name>: OK <summary>; self-test N/M planted rejected` | governance.r6_readme_status, docs.r6_readme_loopback_wording, docs.r6_engines_determinism_scope, docs.r6_spec215_soft_tempo |
| `style-band-sources` | none | `style band sources: OK` | governance.r6_style_band_sources |
| `holdout-sealed` | `--self-test` / `--all` / none ; `--holdout-root DIR` ; `--seal --out FILE` (former seal_holdout.py) | `holdout sealed: OK` | governance.r6_holdout_sealed |
| `fixture-manifest` | `--self-test` / `--all` / `--write-manifest` / `--write-seeds` | `fixture manifest: OK (...)` | governance.r6_fixture_manifest |
| `draw-targets` | none (print) / `--write` | JSON list / `wrote 24 sidecars to ...` | (used by fixture-manifest and self-test) |
| `journey-record-hygiene` | `--core-tests EXE [--ws EXE] [--python EXE] [--qt-bin DIR]` | `round5 journey record hygiene: OK oracles=N regenerated=N runs=2 selftest=4 (...)` | governance.round5_journey_record_hygiene |
| `known-answers` | `--check|--write FIXTURE` | `known answers: OK family=F cases=N` | (selfTest only) |
| `studio-cli` | `core|deterministic|parity --ws EXE --core EXE --song FILE --schema FILE --scratch DIR [--transcript FILE]` | `studio_cli_check: OK <mode>` | cli.r6_studio_core, cli.r6_studio_deterministic, cli.r6_studio_core_host_parity |

Defect wording: verbatim from the Python checks.
