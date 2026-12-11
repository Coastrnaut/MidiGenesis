# Quickstart: re-check RP-031

Git Bash from the worktree root; no binary run, no run output read before T6.

1. `sha256sum docs/lab/paper/v2/rp031-report.md` → the skeleton pin in fill-record §1 (before T6).
2. `git show 3190b5597:scripts/experiments/stats.py | sha256sum` and the same for
   `src/analysis/experiment_stats_proportion.cpp`; `grep midigenesis_ws.exe docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`
   → the three method-8 pins in fill-record §3.
3. Recount empty cells per table with the awk line in fill-record §2 → equals the inventory total.
4. After the fill: the same awk line gives 0; every number has a trace row (fill-record §4).
5. `grep -c "\- \[ \]" specs/rp-031-rc1-stage2-report/checklists/*.md` → 0 each.
