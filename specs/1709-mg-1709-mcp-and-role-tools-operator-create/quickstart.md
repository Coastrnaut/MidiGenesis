# Quickstart: MG-1709

Build the targets (through the build token, see CLAUDE.md): `midigenesis`, `mg_core_tests`.

Run the test:

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0254\.ac02_plan_size_limit_parity$"
```

Expected: the last line is `plan_size_parity_check: OK (3 cases, 12 calls, planted mismatches caught 2/2)`.

By hand: make a plan file over 256 KiB and run `midigenesis mgl validate big.mgl`. Expected on stderr:
`error: the MGL plan is N bytes; the limit is 262144 bytes (256 KiB); shorten the plan or split it into sections`, exit 5.
The MCP tool `mgl.validate` with the same text returns the same message after the code `mgl.plan_too_large`.
