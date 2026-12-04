# Data model: MG-836 (R6-260)

## Check (subcommand registration)
- name: kebab-case subcommand, unique (duplicate refused, exit 2)
- summary: one line for `mg_repo_check list`
- run(Context) -> exit 0/1/2
- selfTest(Cases&) -> planted cases (may be empty)

## Context
- root: repository root (absolute)
- files: optional list-file path
- args: remaining check arguments

## File list
- sorted, unique repository-relative `/`-separated UTF-8 paths of existing regular files

## Defect
- file (repository-relative), line (1-based), text; printed in the check's own line format

## Registration list (`<build>/repo_check/registrations.txt`)
- one line per `mg_add_repo_check`: `<ctest name>\t<subcommand>`

## Parity record (`tests/repo_check/parity/<batch>.json`)
```json
{"batch": "R6-260", "mg": "MG-836",
 "checks": [
  {"check": "active-scope",
   "tests": ["governance.active_scope", "governance.active_scope_negative"],
   "replaces": ["scripts/scope_check.py", "tests/scripts/test_scope_check.py"],
   "cases": [{"case": "current-tree",
              "old": {"exit": 0, "defects": 0, "defects_digest": "<16 hex>"},
              "new": {"exit": 0, "defects": 0, "defects_digest": "<16 hex>"}}]}]}
```
Rules: every registered test in exactly one record under its subcommand; every record test registered; old == new for
every case; a record with `replaces` has a `current-tree` case and none of its replaced files exists. Native checks
(no Python predecessor) have `replaces: []` and may have no cases.
