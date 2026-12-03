# MG-381 Branch creation: research notes

Round 3 research note (one file per feature). Source S656 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; S652 (Pro Git, Git Objects) was registered with MG-377 and also informs this
feature. Each was read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased. Nothing was downloaded or
committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S656 | Git, git-branch | DESCRIPTION; OPTIONS -f/--force | A new branch head points at a start point (branch, commit or tag) without switching to it; an existing branch is reset only with an explicit force option. | An alternative is one new branch record whose head and fork point are the source version; no existing head or record changes; existing names are refused, never reset. | Forced reset of an existing branch name (moves a head sideways); switching on creation (MG-382 is separate). | `core.workspace_branch_creation_standalone` checkCreateFromAnySource |
| S652 | Pro Git 10.2, Git Objects | Object Storage | Content-addressed objects are stored once and named by their content. | The alternative shares the source's stored content: no new content item is written by creation. | Copying content into new blobs. | checkCreateFromAnySource (blob count and bytes unchanged) |

## Design summary

- `createBranch` (MG-322) now delegates to one transaction that refuses names equal ignoring ASCII case, verifies the
  source content through the verified blob store, inserts the branch and records the source (version, content hash,
  source branch head token or version name) in `branch.created`.
- `createBranchFromVersion` starts an alternative at a named version (MG-380) and refuses a name whose recorded content
  identity no longer matches.
- Each new branch starts with empty undo stacks (MG-379) and satisfies the MG-377 branch-chain rule.

## Limitations

- No studio UI or shared JSON command for creating from a named version yet (the existing `branch.create` command
  covers version ids and branch heads).
- Branch-name comparison ignores ASCII case only.
- Branch switching, diff and merge are MG-382..MG-385.
