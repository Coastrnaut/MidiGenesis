# Planted runbook (MG-1224 self-test)

```text
mg_evidence lane-switch announce --lane T1 --protocol P --lane-log L --cell C --attempt1-log A --run-dir D
mg_evidence backend-check --cells C \
  --analysis U --json
mg_repo_check cli-auth --self-test
```
