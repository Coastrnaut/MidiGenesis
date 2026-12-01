# Data model: MG-377 Revision graph

No new tables. Existing records (include/midigenesis/workspace/store.h):

| Entity | Fields used | Rules |
|---|---|---|
| RevisionRecord (node) | id, sequence, branch, envelopeHash, scoreHash, planState, planHash, constraintHash, lockHash, author, reason, scope, createdAt, parents | immutable once stored; sequence unique, contiguous from 1; parents exist, distinct, each with a smaller sequence; at most 8 |
| BranchRecord (head) | id, name, kind, head, forkedFrom, archived | head exists; head only advances to a descendant; main's first-parent chain of main revisions reaches the root; another branch's chain of its own revisions ends at forkedFrom |

New in-memory types (revision_graph.h):

| Type | Fields |
|---|---|
| GraphFinding | code (`ws.graph.*`), subject (40-char typed id or empty), detail (bounded text, ids only) |
| GraphReport | nodes, edges, branches, contentChecked, findings; `ok()` = no findings |
| RevisionGraph | node map by id, branch list, children index, maxSequence |

Finding codes: `ws.graph.head_missing`, `ws.graph.parent_missing`, `ws.graph.parent_order`, `ws.graph.parent_duplicate`,
`ws.graph.parents`, `ws.graph.cycle`, `ws.graph.sequence`, `ws.graph.root`, `ws.graph.branch_missing`,
`ws.graph.orphan`, `ws.graph.fork`, `ws.graph.content`.

State transitions: a branch head moves V -> W only when V is an ancestor of W (normally W's first parent is V).
