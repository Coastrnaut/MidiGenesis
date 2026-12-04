# Contract: docs/lab/engineering/rounds/round6/evidence-build.json (written by R6-230), as read by the runner

`{"schema": "midigenesis.r6.evidence_build.v1", "source_commit": "<40 hex>", "fixture_set_sha256": "<64 hex>",
"configurations": {"release" | "core-release" | "fp-fast-probe": {"preset", "build_type", "fp_mode", "qt", "compiler",
"engine_version", "clis": ["midigenesis", ...]}}}` (R6-230 may add fields).
Binaries: `<bin-root>/<configuration>/<cli>.exe`. Check per used configuration and listed CLI: file exists and
`--version --json` reports sourceCommit, buildType, fpMode, qt, compiler equal to the record (first difference named:
`wrong_build: <cli> <configuration> <field> <got> != <want>`). Binary sha256 is informational only.
