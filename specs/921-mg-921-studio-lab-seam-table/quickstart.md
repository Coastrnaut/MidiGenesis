# Quickstart: MG-921

```
studio lab seam-table --input tests/fixtures/mgl/genres/pop.mgl --seeds 11,12 --mode boundary-aware --json
ctest --preset agent-ninja-release -R "^(core\.r7_seam_table|cli\.r7_seam_table|core\.r7_seam_table_mg766_null)$"
```

Expected: exit 0; one record per seed; boundary-aware records with mg766_differs null and the C14 reason; fields equal
tests/fixtures/r7/seam_table/oracle.json.
