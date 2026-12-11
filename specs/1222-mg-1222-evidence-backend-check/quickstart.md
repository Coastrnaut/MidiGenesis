# Quickstart: MG-1222

```text
ctest --preset agent-ninja-release -R "^evidence\.r8_cli_backend_check$"
mg_evidence backend-check --cells tests/evidence/cli_backend/fixtures/plans/cells.jsonl \
  --analysis tests/evidence/cli_backend/fixtures/plans/split.json
```

Expected: the split plan passes; `pooled.json` exits 5 with `backend_check.pooled`.
