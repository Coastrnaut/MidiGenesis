# Contract: slim evidence.py (row O9)

- Every form of plan.md's verb table keeps its options, exit codes (0, 2, 3, 5, 7 as it has them today), stdout bytes,
  stderr text and written files.
- mg_evidence is started without `--json`, with the same argv after the verb mapping, test-only options passed
  through; stdout, stderr and exit passed through unparsed.
- mg_evidence location: `--evidence-bin DIR`, `MG_EVIDENCE`, the `--dev-bin`/`--bin-root` folder, the build trees;
  absent: exit 3 `error: mg_evidence not found (looked in: <list>)`.
- `cli-reference ...`: exit 2 `error: cli-reference was replaced by the catalog page target (see MG-916)`.
- `research.r7_evidence_slim`: PASS `r7_evidence_slim: OK`, FAIL `(^|\n)FAIL `; registered only if TARGET midigenesis_ws
  AND TARGET mg_evidence; TIMEOUT 900; one planted case with a wrong expected exit must fail.
