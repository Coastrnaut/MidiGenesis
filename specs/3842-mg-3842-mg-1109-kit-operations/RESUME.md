# Resume note (MG-3842, slot 6)
Specify done. Next: clarify, plan, checklist, tasks, analyze, implement. Implementation starts from
`git revert --no-commit c28088b659` (conflicts in tests/evidence/CMakeLists.txt keep both sides; run.cpp keep HEAD lines
plus `ctx.prepared`), then rename the op ids to scoped_s, scoped_s_nolock, scoped_w.
