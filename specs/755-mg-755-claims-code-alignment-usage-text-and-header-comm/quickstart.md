# Quickstart: Claims-code alignment (MG-755)

From the slot root (Git Bash), through the build token wrapper (CLAUDE.md slot rules):

```text
cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release
ctest --preset agent-ninja-release -N -R "^(cli\.r6_ws_album_usage_verbs|core\.r6_metric_catalog_comment)"   # Total Tests: 2
ctest --preset agent-ninja-release -R "^(cli\.r6_ws_album_usage_verbs|core\.r6_metric_catalog_comment)" --output-on-failure
```

Expected: both verb sets printed and equal; catalogue comment count = catalogue size (39); both `... OK` lines.
Contract: [contracts/claims-text.md](contracts/claims-text.md).
