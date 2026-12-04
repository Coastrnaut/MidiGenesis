# MG-330 Composer session bridge: research notes

Round 3 research note (one file per feature). Source S524 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.
Design basis: ADR R3-0001 ownership table and autocreator.md sections 2 (panel owns state and coordinator separately;
approval copies the score), 5 (persist validated candidates and decisions; resume from a committed boundary; no
automatic network on reopen) and 6 (truthful task states such as interrupted).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S524 | Qt, Model/View Programming | Introduction; model/view architecture; using models and views | Separating how data is stored from how it is presented lets several views share one model and stay consistent through signals; views can be created and destroyed independently. | The composer session's coordinator, staging state, run and status belong to a service owned by the studio window; panels are views that can be closed, recreated or switched without losing any task or proposal. | Hiding instead of destroying the panel (state still dies with the panel and with the process); persisting panel widgets' contents (no single authority). | `test_session_workspace` panelRecreationKeepsSession |

Persisted across restarts: the session record (`mg.composer.session/1`) in the checkpoint draft bundle and every staged
proposal's candidate as an agent revision on a draft branch (MG-329 storage). Not persisted: coordinator internals and
the run log; after reopening, unfinished work is labelled interrupted and nothing is sent to any provider. Limitations:
automated tests only; no claim about the musical quality of any proposal.
