# Quickstart: MG-1064

Build through the build token; run `ctest --preset agent-ninja-release -R "^core\.(dynamics_articulation|rhythm_guide)$"`
through the test token. Expected: `dynamics_articulation_check: OK` (crescendo hand values, locked lead exact,
zero-velocity and locked refusals, staccato/legato hand values, 4 planted oracle faults reported).
