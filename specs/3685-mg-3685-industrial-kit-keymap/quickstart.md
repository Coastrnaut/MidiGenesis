# Quickstart: MG-3685

1. `ctest --preset agent-ninja-release -R "analysis.must_sound"`: profile lookup returns 18 lanes; its hash equals
   the canonical fingerprint; unknown profile refused.
2. `ctest --preset agent-ninja-release -R "industrial_keymap"`: planted industrial cases (silent 47 on lane 12, lead
   trigger outside 60..104 unknown, new keys on 01 Kick and 24 Piano and bells unknown, a too-short note) give equal
   product and oracle sections; both options together exit 2; all-mapped step passes.
3. accept.py `--keymap-profile industrial` cases in accept_test.py (loads, stale refused, exclusive).
