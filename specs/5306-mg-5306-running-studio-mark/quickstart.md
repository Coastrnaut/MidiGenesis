# Quickstart: checking MG-5306

Prerequisite: a Release build of `mg_core_tests` that contains the feature (built where the lead says; not in w-5306).

1. `ctest --preset agent-ninja-release -R "^backlog\.mg_5306\.running_mark$" --timeout 900` → passes. The case prints
   `case running_mark` and `api_verb_route_check: OK (running_mark)`.
2. `ctest ... -R "^(core\.api_verb_route|backlog\.mg_5277\.reserve_without_record|backlog\.mg_4803\.record)$"` → pass (the case
   list `all` runs running_mark too).
3. Red before the fix (tests first): the same case against the route of the commit before the fix fails at the stray-file and
   tidy checks on every platform, and at the thread check on Windows only.
4. FR-003: read `giveBackNeverSent` in src/ai/api_verb_route.cpp: `running/` is read only after at least one candidate was found.
