# Quickstart: re-check RP-210

Git Bash; no run file, build or binary.

1. `sha256sum docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md` → matches the hash in the reports header
   (after the research lead commits).
2. Copy the plan's code blocks to scratch files and run `python -I` → the synthetic checks print the values in the
   plan's §6 (RP-208 golden row; planted T2 effect recovered inside its interval).
3. `grep -c "not evidence" docs/lab/research-review-audit/lanes/t1-t2-reports.md` → one per caption and title.
4. `grep -n "source:" docs/lab/research-review-audit/lanes/t1-t2-reports.md` → every figure slot has a source.
5. `grep -c "\- \[ \]" specs/rp-210-t1-t2-reports/checklists/*.md` → 0 each.
