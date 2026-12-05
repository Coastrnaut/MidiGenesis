# Retired checks (MG-869, R6-293)

MG-869 (reduced scope, lead split of 2026-12-05) deletes `scripts/run-gates.ps1`, whose successor is the portable gate
runner `cmake/gate.cmake` (`cmake --workflow --preset gate`, MG-841). The harness that tested the PowerShell runner's
gate worktree mode is retired with it, not ported: the CMake runner's worktree mode is covered by
`governance.r6_gate_workflow_manifest_equal` and `governance.r6_gate_workflow_resume` (MG-841).

The retired CTest registration was run once with its registered command (`ctest --preset windows-msvc-release -R
^governance\.run_gates_worktree$ -V`) on the feature's base (main 177d0c630, before any deletion). The output is stored
under `.autonomy/evidence/MG-869/retired/` (home paths redacted to `%USERPROFILE%`); the sha256 is that of its LF text.
Script blob is `git rev-parse <commit>:<script>`; the harness blob is
`e4407bad2404658f579fe7a4a99e2a1fd06dae75` (`tests/scripts/test_run_gates_worktree.py`). This page is separate from
`retired-checks.md`, whose check (`governance.r6_retired_checks_recorded`) is pinned to the 17 names MG-867 retired.

| CTest name | script | verdict | exit | output sha256 | output | commit | script blob |
|---|---|---|---|---|---|---|---|
| governance.run_gates_worktree | scripts/run-gates.ps1 | pass | 0 | 79a14ffae39709210544c26080872a1dfff2f4f807c5030ae6e8bdb6a76f8bcc | .autonomy/evidence/MG-869/retired/governance.run_gates_worktree.log | 177d0c630b04744ca92d2a82ed3e09308ef84b4a | b07e2e0abcb2ebf371b7ed8e2d7c5d26f0dc20f4 |
