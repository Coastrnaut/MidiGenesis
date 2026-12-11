# Quickstart checks: RP-237

1. Row count equals the RP-189 records still tracked (539). Expected: equal.
2. Rows with verdict "stays" and a proposed path. Expected: 0.
3. Rows whose reasons include registration, hash-pinned or manifest and verdict other than "stays". Expected: 0.
4. README draft group counts equal table counts. Expected: equal.
5. `git status --short` shows only new folders. Expected: yes.
