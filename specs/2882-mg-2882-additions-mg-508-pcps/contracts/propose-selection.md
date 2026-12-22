# Contract: proposeSelection (MG-2882)

`Result<ws::SavedCandidate> orch::proposeSelection(ws::WorkspaceService& service, const SelectivePreview& preview,
std::string agentRole, std::string reason, std::optional<ws::ProviderRef> provider = std::nullopt)`

| Check (in order) | Refusal | Writes |
|------------------|---------|--------|
| preview has problems | `cand.partial.unsafe` | nothing |
| proposed envelope hash differs from previewHash | `cand.partial.preview` | nothing |
| target head token differs from the staged token | `ws.service.stale` | nothing |
| the preview result equals the target head (for example only locked notes selected) | `ws.service.noop` | nothing |
| workspace read-only, lock changes, store errors | `ws.service.*`, `ws.store.*` (from the save) | nothing |
| otherwise | - | one agent_patch version on a new draft branch `partial-<n>` |

Guarantees: the returned hash equals `preview.previewHash`; the target branch is unchanged; the candidate is unchanged.
Approval: `ws::acceptStoredCandidate(person, saved.revision, saved.hash, targetHeadToken, label, saved.origin)` writes
one approval version on the target whose content hash equals the preview hash; an agent's approval is refused by the
service.

Check program `mg_core_tests propose_selection_check <mode>` prints:
- `propose_selection_check: OK propose (3 identities equal, target +0 then +1, draft +1, oracle notes equal)`
- `propose_selection_check: OK refusals (unsafe, preview, stale, locked, agent approval, read-only: 0 versions written)`
- `propose_selection_check: OK planted (2/2 caught)`
