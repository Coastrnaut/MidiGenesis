# Quickstart: MG-1301

Build the targets (through the build token), then run:

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0015\.|^test_local_detect$|^cli\.r6_studio_keys|^gui\.r6_keys_panel$|^backlog\.cap_0014\."
```

Expected: every listed test passes; no test opens a network connection (planted model lists, in-memory secure stores,
test key prefix and scratch ledgers). Manual look (optional, no network): `midigenesis_ws studio keys list --json` shows
a `saved_key` entry beside the ring rows and never any key text.
