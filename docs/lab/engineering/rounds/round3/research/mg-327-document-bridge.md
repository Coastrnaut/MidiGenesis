# MG-327 Document bridge: research notes

Round 3 research note (one file per feature). Sources S520, S521 and S523 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md. Each was read live on 2026-11-30 as a read-only page fetch. Claims are
paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S520 | Fowler, Optimistic Offline Lock (P of EAA catalog) | Catalog entry summary | Validate before commit that no other session changed the data, inside one system transaction; roll back on conflict. Suited to low-conflict work. | Every studio gesture and approval names the token it was prepared against; the service compares it inside the write transaction and refuses a moved head. | Last writer wins (silent overwrite); pessimistic per-edit lock (the project lock already admits one writer process). | `core.workspace_document_bridge_standalone` checkSharedStaleAndLockTable |
| S521 | Qt, QUndoStack | Detailed Description; Clean State; push() | Pushing after an undo deletes the undone commands; the clean index can become unreachable. | Familiar undo/redo semantics (new edit clears redo) over an append-only history: undo and redo append versions equal to their targets. | Moving the branch head back (rewrites history); an undo stack of score copies (second authority). | checkUndoRedo |
| S523 | RFC 9110 section 13.1.1 If-Match | 13.1.1; 13.2.2 | A precondition on the current representation prevents lost updates; strong comparison; the method is not performed when false. | Approvals pass the proposal's base token unchanged (strong equality); a refresh never revalidates an old proposal implicitly. | Re-basing proposals automatically (later orchestration feature, must be explicit). | checkSharedStaleAndLockTable (old proposal stays stale after refresh) |

Limitations: the catalog page is a summary, not the book chapter; QUndoStack describes an in-memory stack; RFC 9110 is
about HTTP resources. None of them is evidence about music editing or musicians; tests here are automated.
