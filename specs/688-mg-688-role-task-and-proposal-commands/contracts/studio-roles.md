# Contract: role and proposals commands (MG-688)
| command | params | result | exits |
|---|---|---|---|
| role list | - | {count, roles[{id,name,tools}]} | 0 |
| role show | args [role] | {id, name, tools[{name, class}]} | 0, 2 |
| role run | args [role], task, provider, events?, max_turns? | {outcome staged|no_proposal, role, provider_class, is_mock, provider_calls, tool_calls, proposals[], main_head} | 0, 2, 3, 4, 7, 10 |
| proposals list | state? | {proposals[]} | 0 |
| proposals show | args [id] | proposal record | 0, 2 |
| proposals accept | args [id], base | {proposal, revision, content_hash} | 0, 2, 7 |
| proposals reject | args [id], reason? | {proposal, state} | 0, 2, 7 |
