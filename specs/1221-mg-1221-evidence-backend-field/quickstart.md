# Quickstart: MG-1221

```text
ctest --preset agent-ninja-release -R "^evidence\.r8_cli_backend_fields$"
mg_evidence backend-fields --in tests/evidence/cli_backend/fixtures/both.jsonl
```

Expected: `backend-fields: ok cells=2 api=1 cli=1`; each planted fixture under `fixtures/bad-*.jsonl` exits 7 with
the code named in its file name map in `fields.cmake`.
