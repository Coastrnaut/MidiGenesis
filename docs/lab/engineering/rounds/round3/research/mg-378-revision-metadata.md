# MG-378 Revision metadata: research notes

Round 3 research note (one file per feature). Source S653 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md. It was read live on 2026-11-30 as a read-only page fetch (about two thirds of the
page). Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S653 | W3C PROV-DM (Recommendation, 2013) | 2.1.1-2.1.3; 5.1.3 Generation; 5.2.1 Derivation; 5.3.1-5.3.4 Agents, Attribution, Association, Delegation | Provenance separates entities, the activities that generate them and the agents responsible; derivation (an update yielding a new entity) and attribution are distinct relations; agents can be persons or software agents acting on behalf of others. | Recording who (author type and role), what (operation), from what (base version and hash, merge parents, restored target) and through which software agent (provider profile and model) makes every accepted change traceable without a transcript. | Free-text author strings; storing provider transcripts as provenance (optional, off by default, private). | `core.workspace_revision_metadata_standalone`; `test_workspace_versions` metadataAfterReopen |

## Design summary

- Metadata is recorded in the payload of the existing append-only `revision.committed` event, written in the same
  transaction as the version; no migration. The reader cross-checks author, branch, base and result with the version
  record and refuses to guess (`ws.service.metadata`) when they disagree or a version has several commit records.
- Provider details are labels (opaque profile id, model label) validated against key-like and e-mail-like text and
  accepted only for agent proposals and the person's approvals; the author of an approval stays the person.
- Versions saved before this feature read as derived metadata (flagged), so attribution is complete without
  rewriting history. The MG-322 payload-key test was updated deliberately to the extended key set.

## Limitations

- PROV-DM is a general vocabulary; no PROV serialization is produced. The last third of the page was not read.
- The existing agent paths (workbench, composer session, MCP proposals) do not pass provider details yet, so their
  versions show provider unknown; wiring them is follow-up work for the orchestration features.
- No shared JSON command exposes metadata yet (the command list is pinned by existing tests).
