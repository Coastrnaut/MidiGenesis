# Quickstart: MG-1223

```text
ctest --preset agent-ninja-release -R "^governance\.r8_cli_auth"
mg_repo_check cli-auth --self-test
```

Expected: `cli-auth self-test: OK` and `cli-auth: OK files=N`.
