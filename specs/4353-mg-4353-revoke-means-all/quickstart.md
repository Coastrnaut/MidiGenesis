# Quickstart: Revoke withdraws every consent, and a new yes works again (MG-4353)

Scripted providers and the planted Claude Code stand-in only; nothing is sent. The consent place is a temporary folder.

```powershell
ctest --preset agent-ninja-release -R "^(backlog\.mg_4353\..*|test_consent|test_consent_gate|test_api_verb_route|test_claude_cli_studio_route|test_consent_dialog)$"
```

Expected: all pass. Planted faults:

| Patch | Fails |
|---|---|
| `planted-4353-revoke-all-leaves-claude-code.patch` (today's button) | `backlog.mg_4353.revoke_all_means_all` |
| `planted-4353-failure-not-said.patch` (today's silence) | `backlog.mg_4353.not_stored_is_said` |
| `planted-4353-dead-connection-kept.patch` (today's kept connection) | `backlog.mg_4353.new_yes_works` |
| `planted-4353-counts-start-at-zero.patch` | `backlog.mg_4353.counts_go_on` |
| `planted-4353-batch-results-do-not-ask.patch` | `backlog.mg_4353.open_batch_stays_reachable` |

By hand, with a test key or none: Provider studio, **Revoke all**; read the line below the button; look at the AI settings, Claude Code.
