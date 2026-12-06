# Quickstart: MG-688
1. `midigenesis_ws studio role list --project P --json` → 20 roles.
2. Write a mock script whose first reply calls `song_propose` with the token from `studio snapshot`; `studio role run harmony --task "..." --provider mock:script.json --project P --json --events` → outcome staged, main head unchanged.
3. `studio proposals accept <id> --base <head> --project P --json` → 0; again → 7 `studio.proposals.not_staged`.
4. Tests: `ctest --preset agent-ninja-release -R "^(core\.r6_studio_role_run|core\.r6_studio_proposal_accept|cli\.r6_studio_roles)$"`.
