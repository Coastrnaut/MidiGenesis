# MG-380 Named versions: research notes

Round 3 research note (one file per feature). Sources S655 and S657 are registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md. Each was read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.
Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S655 | Git, git-tag | DESCRIPTION; DISCUSSION - On Re-tagging | A tag names a specific object; annotated tags record tagger, date and message; moving a tag others may have seen is discouraged in favour of a new name. | A named version records the version and its content identity, author and time; an active name is never moved; moving is remove-then-name and both stay in history. | Labels that follow a branch head; in-place rename. | `core.workspace_named_versions_standalone` checkNamesPersistAndResolve |
| S657 | Git, git-check-ref-format | DESCRIPTION rules 1-10 | Ref names forbid control characters, spaces and revision-syntax characters, among other rules. | Version names are labels: keep the control-character and length rules, allow spaces and non-ASCII letters, compare ignoring ASCII case. | Git rules verbatim (no spaces); no rules. | checkRefusals (name rules) |

## Design summary

- `version.named` / `version.unnamed` events keyed by the workspace id (one indexed lookup, append-only, no migration);
  the active set is their fold. Uniqueness is decided inside the write transaction.
- Resolving checks the stored version's content identity against the recorded one (`ws.version.content`) and decodes
  through the verified blob store; damage is reported, never substituted.
- Only the person names or removes names; assistants and system processes are refused.

## Limitations

- No studio UI or shared JSON command yet; front ends call the service.
- Case-insensitive comparison covers ASCII letters only; names differing only in non-ASCII letter case are distinct.
- Git's guidance concerns shared repositories; a local workspace has one owner, so the re-tagging argument is weaker
  but still keeps names trustworthy for restore and comparison.
