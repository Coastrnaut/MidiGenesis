# Contract: `workspace.commit_song` stale proposal refusal (MG-4670)

Inputs and the success answer are unchanged (MG-3757 contract). One refusal case is added.

| Condition (checked in this order) | Code | Stored |
|---|---|---|
| unknown or closed session | `mcp.workspace.unknown_session` | nothing |
| unknown song | `mcp.workspace.unknown_song` | nothing |
| role-restricted session | `mcp.workspace.propose_only` | nothing |
| unknown proposal | `mcp.workspace.unknown_proposal` | nothing |
| **proposal base differs from the song head (new)** | `ws.service.stale` | nothing; proposal kept |
| caller `base_revision` differs from the head | `ws.service.stale` (service) | nothing; proposal kept |
| otherwise | success: new revision; proposal removed | one version |

Message for the new case (owner wording, draft): `proposal <id> was prepared on <base token> but the song is at
<head token>; prepare the change again with workspace.revise_song; nothing was stored`.
