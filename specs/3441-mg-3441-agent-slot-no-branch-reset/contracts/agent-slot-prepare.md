# Contract: `cmake -DSLOT=N -DBRANCH=B [-DRESET_BRANCH=ON] -P cmake/agent_slot.cmake`

- new B: `agent_slot: slot-N on branch B from BASE (<short>)`, exit 0.
- contained B: `agent_slot: slot-N on existing branch B (<short>, already in BASE)`, exit 0.
- unmerged B without the flag: CMake error `agent_slot: branch B has <n> commit(s) that BASE does not contain;
  refusing to move it (pass -DRESET_BRANCH=ON to reset it to BASE)`, non-zero exit, no git change.
- unmerged B with RESET_BRANCH=ON: B reset to BASE, `agent_slot: slot-N on branch B from BASE (<short>)`, exit 0.
- Earlier refusals (dirty slot, bad SLOT, missing BRANCH) and configure behaviour are unchanged.
- release of a slot (or preparation) on a detached HEAD with commits no branch, remote branch, tag or BASE holds: CMake
  error naming the commit, the count and `git branch <name> <commit>`, non-zero exit, no git change, no pre-merge check.
