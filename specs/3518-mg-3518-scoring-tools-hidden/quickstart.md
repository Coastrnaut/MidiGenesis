# Quickstart: MG-3518

Build (slot root): the agent-ninja-release preset through the build token. Then:

1. `ctest --preset agent-ninja-release -R "^fullsong\.fsa_" --timeout 900`: the comparison mock run offers only the five
   readers; the planted run fails every provider window with `comparison.scoring_tool` and sends nothing; the option
   refusals exit 2; the defaults-identity golden is unchanged.
2. `ctest --preset agent-ninja-release -R "^core\.fullsong_records" --timeout 900`: rows carry `stopped_at_tool_limit`
   (1 on an accepted window whose first attempt hit the limit, 0 otherwise).
3. `ctest ... -R "^fullsong\.fs"`: the other fullsong suites pass unchanged apart from the new fields.
