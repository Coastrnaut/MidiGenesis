# Data model: Build slots as a CMake script (MG-842)

## Slot
- number: integer 1..8 (other values refused)
- path: `<checkout top level>/.claude/worktrees/slot-<number>`
- head: branch name or `HEAD` (detached)
- state: clean | DIRTY (any line in `git status --porcelain --untracked-files=normal`)
- build: built | cold (`build/windows-msvc/CMakeCache.txt` exists)

State transitions: absent -> (prepare) on branch; on branch -> (prepare B2) on branch B2; on branch -> (release,
clean, pre-merge 0) detached at base; DIRTY -> refused for prepare and release (no transition); pre-merge non-zero ->
release refused (no transition); absent -> release: no-op, exit 0.

## Pre-merge check
- command: `PREMERGE_COMMAND` or default `<python> -I <slot>/scripts/premerge_check.py`
- appended args: `check --repo <slot> --branch HEAD --base <base> [--feature MG-NNN]`
- result: exit code (0 pass, non-zero fail)

## Parity record (evidence)
- per step: step id, exit class (0 | non-zero), normalised output lines, slot state (head, commit, clean, worktree list)
