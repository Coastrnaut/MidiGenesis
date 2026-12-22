# Quickstart: MG-1302

Build `session_key_check` and the MG-1300 targets through the build token, then run:

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_001[46]\."
```

Expected: all pass; no network use (mock keyring, mock model list); no file in the test's temporary folder contains the
canary key.
