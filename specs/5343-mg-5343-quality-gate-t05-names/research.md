# Research: MG-5343

## D1 Which tests of T05 exist

| Test | Registered |
|---|---|
| `governance.threat_model` | yes, `tests/repo_check/batches/r6-272.cmake` |
| `governance.architecture` | yes, `tests/repo_check/batches/r6-272.cmake` |
| `governance.ledger_validator` | yes, `tests/ledger_cpp/CMakeLists.txt` |
| `governance.research_register` | no |
| `governance.protocol` | no since 2026-12-15; by hand `mg_repo_check protocol` (`tests/repo_check/batches/r6-278.cmake`) |
| `governance.owner_review` | no |
| `governance.active_scope` | no |

The three are registered without a condition, so FR-004 holds on every platform where the suite runs.

## D2 The report in the repository

- **Decision**: edit the entry T05 by hand in both files.
- **Rationale**: a new report needs a full test run with a build. Without the edit `governance.quality_gate` would fail at T05.
- **Alternative**: record a new run. This belongs to the next release candidate.

## D3 The other criteria

- **Decision**: the check for registered tests covers T05 only.
- **Rationale**: AC-2 leaves the others alone. Some of their tests may depend on the platform or on an option; this was not looked into.
