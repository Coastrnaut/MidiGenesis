# MG-329 Workbench bridge: research notes

Round 3 research note (one file per feature). Source S523 (RFC 9110 section 13.1.1, registered with MG-327 and MG-329
in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md) was read live on 2026-11-30. Claims are
paraphrased. Design basis: ADR R3-0001 ownership table (workbench proposals become persisted candidates; approve =
commit request) and the autocreator.md section 5 commit protocol (persist a validated candidate before it is shown).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S523 | RFC 9110 | 13.1.1 If-Match | A state-changing request can be made conditional on the exact current representation (strong comparison) so parallel agents do not overwrite each other; when the condition is false the method is not performed. | Acceptance is conditional on two exact values: the base revision token of the preview and the content hash of the previewed candidate; the committed version's hash must equal the preview hash. | Recomputing the proposal at approval time (could differ from what was heard); weak similarity checks (would accept changed music). | `core.workspace_workbench_bridge_standalone`; `test_workbench_workspace` |

Code inspection (repository, not an external source): MG-322 refuses agent commits to the main branch and only the
person may approve, so storing candidates as `agent:workbench` revisions on draft branches cannot change accepted
music. Limitations: automated tests only; audition plays the persisted candidate but no listening result is claimed.
