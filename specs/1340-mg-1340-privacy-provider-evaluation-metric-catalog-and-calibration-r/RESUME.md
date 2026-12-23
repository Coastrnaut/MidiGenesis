# Resume: MG-1340 (slot 2, branch feat/r7-g011-privacy)

Stage: implement. Written 2026-12-22 (EST): tools/evidence/arm_registration.cpp (compiled once alone with the slot's
flags, no warning), the shared-list lines, 19 planted fixture pairs, tests/evidence/arm_registration/check.cmake, its
registration and the dropped-tests row. Open: T012 (build mg_evidence in the combined build, run the test regex,
interface-index check, cmake-script-policy, plan Results).
Notes for review:
- T004's helper sits in arm_registration.cpp (`micros`, comment naming worstMicrosOf at real_validation.cpp:471); the
  task text names the source line, not a second copy there.
- `per_brief` is a JSON object (data-model.md); canonical JSON sorts its keys, so "registration order" cannot hold.
- `--json` prints the tool's usual envelope; the compact canonical report with a final LF is the `--out` file.
- Honesty: the test program keys are base names, and `check.cmake` is already reasoned by the r8-s2-ne6-token-bound
  entry (a program may stand in one entry only), so T011's "reviewed entry" is that existing one; renaming the driver
  would give it its own entry.
Delete this file at T012.
