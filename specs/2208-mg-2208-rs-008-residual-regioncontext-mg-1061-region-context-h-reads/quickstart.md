# Quickstart

1. Build `mg_core_tests`; run `ctest --preset agent-ninja-release -R "^backlog\.cap_0567\.ac01_generate_with_chosen_section_context$"`.
   Expected: pass (see [contracts/section-context.md](contracts/section-context.md)).
2. Run `-R "^core\.(region_context|motif_continuity|fair_ab).*"`: unchanged results.
3. Planted fault: ignore the chosen window in buildRegionContext; expected: the check fails on the window line.
