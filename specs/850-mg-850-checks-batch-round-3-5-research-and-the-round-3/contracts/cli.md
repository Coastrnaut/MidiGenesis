# CLI contract: mg_repo_check subcommands of batch R6-274

Exit codes for all: 0 pass, 1 defects, 2 unreadable input or usage error. Common options from the framework:
`--root DIR`, `--files LIST`.

| Subcommand | Options | Pass line |
|---|---|---|
| round3-research | `--feature MG-304..MG-308|all` (default all), `--self-test`, `--plant DIR` | `round3 research MG-30N: OK (...)`; self-test `round3 research selftest: all N defects detected` |
| round4-research | `--feature MG-583` (required), `--register PATH`, `--self-test`, `--plant DIR` | `round4 research MG-583: ... 0 defects`; self-test `round4 research negative: N/N mutations rejected, 0 failures` |
| round5-research | `--note PATH`, `--register PATH`, `--self-test`, `--plant DIR`, `--dump-register` (parity only: canonical JSON of the loaded register) | `round5 research MG-613: 32/32 features, ... 0 defects`; self-test `round5 research negative: N/N mutations rejected, 0 failures` |
| round3-guides | `--feature MG-572|MG-573|MG-574|MG-604`, `--tests-file FILE`, `--ctest-json FILE`, `--self-test`, `--plant DIR` | `round3 guide MG-XXX: OK (...)`; self-test `round3 guides selftest: all N defects detected` |

Defect line formats are those of the replaced scripts (see spec FR-002). Driver:
`cmake -DCTEST=... -DBUILD_DIR=... -DCONFIG=... -DREPO_CHECK=... -DROOT=... -DFEATURE=MG-XXX -DOUT=... -P
tests/repo_check/r6-274/guides_driver.cmake`.
