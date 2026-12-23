# Quickstart: MG-1340

Agent-doable validation (planted records only, no paid tool run):

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_evidence`
2. Test: `ctest --preset agent-ninja-release -R "^backlog\.cap_0054\.ac01_check_paid_arm_d_registration$"` (through the
   test token). Expected: "arm registration: OK"; the planted `k-minus-1` pair exits 7 with `plan_count` naming P004.

Operator/researcher use (never an agent): after the frozen tool's `bench --dry-run yes` for arm D, write the
registration file and run `mg_evidence arm-registration check --registration reg.json --dry-run O/00-dry-d/dry-run.json`;
start the paid arm D line only on exit 0. See contracts/arm-registration-check.md.
