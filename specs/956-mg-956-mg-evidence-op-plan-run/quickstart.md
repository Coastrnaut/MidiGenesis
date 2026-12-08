# Quickstart: `mg_evidence op` (MG-956)

Build (slot): `cmake --build --preset agent-ninja-release` through the build token.

```
ctest --test-dir build/windows-msvc-ninja -C Release -R "^(evidence\.r7_op_plan)$"
```

Expected: `r7_op_plan: OK (...)`: every template argv, the E93 plan and the refusal table equal studio.py's.
Manual: `mg_evidence op studio info --input SONG --session demo --sessions WORK --root WORK --bin BIN` prints a
completed mg.r6.operator/0 document (see contracts/op-cli.md).
