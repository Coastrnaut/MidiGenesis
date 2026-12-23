# Quickstart: MG-3461

From the slot root, after a Release build (agent-ninja-release):

```text
ctest --preset agent-ninja-release -R "^core\.(shell_recovery|net_recovery_codes)" --timeout 900
```

Expected:
- `core.shell_recovery` prints `shell_recovery_check: OK (46 codes)`.
- `core.net_recovery_codes` prints `net-recovery-codes: OK codes=18`.
- `core.net_recovery_codes_planted` passes because the check fails on the planted file and names `net.planted`.

Manual reading: `recoveryText(recoveryMessage("net.redirect"))` gives the cause "The model address tried to send the
request to another address, and the request did not follow it." and the action "Check the endpoint address in the AI
settings, then try again."
