# Data model: MG-579 Release and packaging docs

| Entity | Fields | Source of truth | Rule |
|---|---|---|---|
| Qt module | name, group (shipped, optional, test-only) | CMake files | documented set per group equals the build set |
| Owner decision | id OD-1..OD-5, required words | packaging review | each present in packaging.md with its words |
| Owner check | name, script/procedure, ledger sub-gate, state | scripts/owner, ledger | script exists; state owner-pending unless sub-gate pass |
| Forbidden claim | regex, allowing sub-gate | checker table | fails unless the sub-gate records real evidence |
| README rule | required phrase/link or forbidden stale phrase | checker table | all required present, no stale phrase |
