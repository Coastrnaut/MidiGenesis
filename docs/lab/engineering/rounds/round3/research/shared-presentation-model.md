# Research notes: MG-392 Shared presentation model

Sources: S670, S671 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S670 Fowler, Presentation Model | View state and behaviour (contents, enablement, selection) move into a model class; views become projections and synchronise with it; the domain model keeps the data | A Qt-free model with view state and a non-owning reference to the one song owner lets every workspace show the same revision, testably | Workspaces observing the document directly; an immutable song copy per publish | `core.shell_presentation`, `test_shell_presentation` |
| S671 Qt QAction | One action object serves menus, toolbars and shortcuts and keeps its state in sync | One dispatcher keyed by action object name gives identical behaviour and refusals from every entry point | Per-widget slots | Refusal table x five sources; undo via menu and button identical |

Design notes (project decisions):

- The model stores the owner's revision token (MG-327 `legacy-<n>` / `w1-<seq>-<hash>`), a publish serial and a
  non-owning song pointer; a view re-reads after every publish. No score, plan, lock or track copy exists in the model.
- Refusal order: unknown, disabled, no song, read-only, stale. The MG-327 compare-and-commit path stays the commit
  authority; the dispatcher's stale check only guards callers that pass the revision they saw.
- Undo and Redo dispatch through the model in both shells; keys, menus and object names are unchanged.

## Limits

- Automated checks only; no usability or user evidence. The pattern sources are practitioner guidance, not studies.
