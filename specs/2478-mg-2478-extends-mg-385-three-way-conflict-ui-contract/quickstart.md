# Quickstart: MG-2478

Regex: `^(backlog\.r8_205\.ac0[12]|core\.workspace_merge_conflict_audition|core\.workspace_merge_conflicts_standalone|gui\.merge\..*|test_studio_merge)$`

Expected: the core check prints "merge_conflict_audition_check: OK"; backlog.r8_205.ac01 shows every loaded side holds only the row's notes after play, switch and a loop repeat; backlog.r8_205.ac02 merges two notes chosen one by one, equal to `resolveConflicts` with those choices. Run through the test token with `-j 8 --timeout 900`.
