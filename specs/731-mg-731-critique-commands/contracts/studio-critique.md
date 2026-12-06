# Contract: critique commands (MG-731)
| command | params | result | exits |
|---|---|---|---|
| critique run | critic? (independent|role), revision?, branch?, role?, provider? | {id, critic, role, revision, content_hash, state, basis, thresholds, findings, report, report_hash, provenance, main_head, main_unchanged, recorded} | 0, 1, 2, 3, 4, 5, 7, 10 |
| critique list | critic? | {count, critiques[{id, critic, role, revision, state, findings, at}]} | 0, 1, 2 |
| critique show | args [id] | the stored critique record | 0, 1, 2 |

Error codes: `studio.usage.critic` (2), `studio.usage.critique` (2), `studio.usage.role` (2), `ws.service.revision` (2),
`studio.critique.provider_required` (7), `studio.provider.unavailable_in_cli` (7), `studio.provider.call_failed` (10).
`basis` is always `diagnostic, not quality`. Later verbs `critique check|counterfactual|consistency` belong to other features.

The stored event holds the report by reference: `report_hash` names a Diagnostic blob (an event payload holds at most 16 KiB); `critique show` resolves it and returns the full report.
