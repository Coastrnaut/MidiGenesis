# Tasks: MG-1622 an agent with shell access cannot change a lock

**CTest regex**: `^backlog\.cap_0225\.ac04_agent_cannot_change_lock$`
**Area regex**: `^(backlog\.cap_0225|core\.workspace_)`, and `^(cli|mcp)\.` because T003 changes the environment of every test

The former T002 (refusal in service.cpp) and T003 (changed expectations of the MG-1226 test) moved to MG-4632.

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-no-flag-needed`: ignore a missing override flag in src/workspace/service.cpp -> the agent session's clear is stored.
- `planted-wrong-name`: record an agent session as a script -> the author of the flagged clear differs.

- [x] T001 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0225.ac04_agent_cannot_change_lock, 1af310c7ef; read: reads-night-2.md section 28) [US1] tests/core_standalone/agent_lock_guard_check.cpp: clear and restore without the flag are refused and store nothing; the flagged clears
  of a person, a script and an agent session name their driver; an agent through the musical tools is refused; an edit of unlocked music is stored
- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0225.ac04_agent_cannot_change_lock, 1af310c7ef; read: reads-night-2.md section 28) [US1] Register `backlog.cap_0225.ac04_agent_cannot_change_lock` in tests/workspace/CMakeLists.txt
- [ ] T003 [US1] tests/tiers.cmake: the agent-session markers of the shell that runs ctest never reach a test; a test that sets one keeps it
- [ ] T004 Run the CTest regex and the area regex through the test token; apply each planted fault, see it fail, take it back
- [ ] T005 Report that the ledger's AC-4 text ("cannot change a lock") goes further than this feature until MG-4632 is decided

## Dependencies

T001 -> T002 -> T004; T003 -> T004 -> T005.
