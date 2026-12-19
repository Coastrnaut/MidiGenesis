# Quickstart: MG-3752

```sh
midigenesis chart-extract CHART --dialect funk --section 3 --lane BASS --boundary-policy preserve --out req.json
midigenesis chart-write req.json --base CHART --transpose 0 --out same.mgchart   # same SHA-256 as CHART
ctest --preset agent-ninja-release -R cli.write_noop_overlap
```
