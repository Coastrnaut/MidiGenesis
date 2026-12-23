# Quickstart: MG-4150

Build `mg_core_tests` (one build for the branch), then `ctest -R "cli.studio.role_draft"`.

| Test | AC/FR | Planted fault (must be rejected) |
|------|-------|----------------------------------|
| cli.studio.role_draft_draft | AC-1, FR-001, FR-003 | the events of a run without the binding (main read) |
| cli.studio.role_draft_read | AC-2, FR-002, FR-006 | an answer without `read` |
| cli.studio.role_draft_unknown | AC-3, FR-004 | a refusal made after a provider call (provider_calls 1) |
| cli.studio.role_draft_note | AC-4, FR-005 | a dry run without the note |

Each prints `role_draft_check: OK <mode>`. Offline, mock provider only, 0 USD.
