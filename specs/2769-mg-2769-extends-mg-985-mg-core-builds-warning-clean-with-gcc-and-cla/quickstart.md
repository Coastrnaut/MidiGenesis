# Quickstart: MG-2769

Check `.claude/worktrees/build-tokens/QUIET` first; use the slot's build and test wrappers (CLAUDE.md slot rules).

1. Build `agent-ninja-release`, then run
   `ctest --preset agent-ninja-release -R "^(core\.(unspecified_order|note_identity_receipts|r7_note_identity|r7_linux_build_part[12])|build\.core_warnings_fatal|governance\.r7_(linux_presets|fp_flags))$" --timeout 900`.
   Expected: all pass; the note-identity log shows 40 pins ok.
2. Linux: push the branch and start `gh workflow run linux-ci.yml --ref <branch>` (a branch push alone does not start it). Expected: the build job passes; a search of its log for `warning:` in the
   core folders finds 0 lines.
3. Before the merge, start windows-ci and macos-ci the same way on the same commit. When the three build jobs are
   green, download the three receipts with
   `gh run download`, run the comparison of contracts/order-and-receipts.md and save its output as
   `evidence/note-identity-three-platforms.txt`. Expected: `note identity: same (3 platforms, 40 of 40 hashes, ...)`.
