# Quickstart: MG-5101

Build `mg_core_tests` (Release, agent preset) and run `ctest -R "backlog.mg_5101|mg_4811|r6_studio_script|refused_proposals|stale_parts"`.

Expected: `backlog.mg_5101.atomic_decisions` passes, and the others stay green.

Planted faults, each turns it red: the merge into main again; the decision recorded in its own line; the list written after a failed script; the target not looked at.
