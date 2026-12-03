# MG-473 Agent handoff view: research notes

Round 3 research note. One new source (S852) and two registered sources (S813, S814) inform MG-473; all are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S852 | W3C PROV-O: The PROV Ontology (Recommendation 2013) | 3.1 Starting Point Terms | Entities, activities and agents linked by used, wasGeneratedBy, wasDerivedFrom, wasAssociatedWith, wasInformedBy. | A task is an activity that used a base version, generated candidates, was associated with a role and provider profile, and was informed by its prerequisites. | Conversation log as hand-off (rejected); re-planned graph (rejected). | `core.agent_handoff` inputs, outputs, edges, traces |
| S814 | W3C PROV-DM | Derivation, invalidation | Provenance records derivation and invalidation of entities. | Stale labels are shown as recorded invalidations with their causing version. | Recompute staleness on view (rejected). | `core.agent_handoff` stale labels |
| S813 | Turpin et al., NeurIPS 2023 | Abstract | Stated explanations can misrepresent why a model answered. | Only the recorded summary is shown, labelled; no reasoning text. | Show reasoning (rejected). | `core.agent_handoff` heading and disclaimer, no reasoning claims |

Decisions without an external source:

- Edges are the stored dependency rows; traces walk those rows (breadth-first) and are returned in queue order.
- "Behind the branch" (base is not the current head) is a fact of stored revisions, distinct from a recorded stale label.
- A candidate's decision is the newest patch decision of the session naming its record.

Limitations:

- No real provider session was inspected; fixtures are scripted mocks, labelled as such.
- No screen-reader session or human walkthrough was performed.
