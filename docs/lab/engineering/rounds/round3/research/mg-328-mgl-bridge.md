# MG-328 MGL bridge: research notes

Round 3 research note (one file per feature). Source S522 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.
The decisive constraint is internal: ADR R3-0001 "Commit path" (detach or exact patches, never silent recompile; the
unsaved source draft is separate from the accepted plan; no new compiler).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S522 | LSP 3.17 specification | VersionedTextDocumentIdentifier; DidOpen/DidSave notifications | The editor owns an open document's content; versions increase with every change including undo/redo; saving is a separate, explicit event. | The MGL editor text is a draft owned by the editor and saved only as a checkpoint draft; the accepted plan changes only through an explicit compile that is previewed against an exact song version. | Compile on each change (destructive, noisy history); treat the editor text as the accepted plan (loses the draft/accepted distinction). | `core.workspace_plan_bridge_standalone` checkDrafts; `test_mgl_workspace` |

Code inspection (this repository, not an external source): the MG-293 workbench reads the plan from
`Composition::metadata["mgl.plan"]` and applies plan transactions over (plan, score). If that key survived a manual
edit, a later proposal approval could rebuild music from a plan that no longer describes the score. The bridge therefore
removes the key whenever the plan becomes detached and keeps it equal to the attached plan otherwise.

Limitations: LSP concerns text editors and language servers, not music; no listening or user evidence is involved.
