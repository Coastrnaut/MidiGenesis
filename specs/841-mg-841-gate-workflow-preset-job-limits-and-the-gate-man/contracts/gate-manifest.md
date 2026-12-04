# Contract: gate manifest (unchanged from run-gates.ps1)

Path: `.autonomy/evidence/<feature>/<run_id>/manifest.json`, rewritten after every step and mirrored to the invoking
checkout in worktree mode. Key order (top level): feature, run_id, source_revision, worktree_dirty, kind, environment,
requested_steps, steps, gate_worktree (worktree mode only). environment: os, machine, cmake, git, powershell, then
cxx_compiler and qt6_dir only when `build/windows-msvc/CMakeCache.txt` existed at prepare. Step: name, command,
exit_code, log, log_sha256, duration_s, finished_utc.

Consumers: `scripts/ledger.py record` (reads source_revision, run_id, kind, steps[].name/command/exit_code/log/
log_sha256) and `ledger.py validate` round-2 rules (source_revision, worktree_dirty, steps). Encoding: UTF-8, BOM
optional for readers (`utf-8-sig`).
