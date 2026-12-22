# Quickstart: MG-1687

1. Build `mg_core_tests` and run `ctest --preset agent-ninja-release -R "^core\.kick_rule_v2$"`: pass line
   `kick_rule_check: OK`. It checks: the pitch-24 fixture (kick on 24, declared) has v2 equal to its key-36 twin and v1
   unknown; a kick-named track on key 24 with no declaration is found; an undeclared song has v2 == v1; an invalid
   declaration falls back to 35/36 and says so; the v2 relationship check equals the twin's counts and finding.
2. Planted faults (must make the check fail, then revert):
   - P1: the v2 rule ignores the declaration (always 35/36).
   - P2: kick-named tracks are not recognised.
3. Regenerated goldens: one appended row; v1 values unchanged (composite pin note, seam oracle note).

Results (2026-12-21, slot-3): P1 caught (kick_rule_check: 5 failures, the declared pitch-24 kit and the v2 check
differed from the twin); P2 caught (2 failures, the kick-named lane was not found); both reverted, the check passes.
