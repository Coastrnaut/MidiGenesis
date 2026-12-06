# Quickstart: studio action audit (MG-694)

1. Build Release (agent-ninja-release) so `midigenesis`, `midigenesis_ws` and `mg_repo_check` exist.
2. Check: `ctest --preset agent-ninja-release -R "^(governance\.r6_studio_action_audit|docs\.r6_studio_action_audit)$"`
   (expect 2 passed; the governance log ends with `... 0 violations, 0 unmapped, 0 defects`).
3. After adding a studio command, MCP tool or IA item: add its coverage to `tests/cli/studio/audit/coverage-map.json`
   and regenerate with the driver in MODE=write (see contracts/audit.md); never edit the generated files.
4. Planted cases: `mg_repo_check studio-action-audit --self-test` prints no FAIL line.
