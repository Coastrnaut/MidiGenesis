# Research: MG-473 Agent handoff view

Sources: S852 (new, W3C PROV-O: The PROV Ontology, Recommendation 30 April 2013), S814 (registered, PROV-DM), S813
(registered, Turpin et al.: stated explanations can be unfaithful), section 6 of the AutoCreator ("Provider handoff
reads durable structured musical state, not raw prior conversation").

## Decision: model hand-offs as provenance (used / generated / derived)
- Rationale: PROV-O's starting-point terms - an activity *used* an entity, an entity *wasGeneratedBy* an activity and
  *wasDerivedFrom* another, an activity *wasAssociatedWith* an agent and *wasInformedBy* another activity - map onto a
  task (activity) that used a base version, generated candidates, was associated with a role and provider profile, and
  was informed by its prerequisite tasks (stored dependency edges).
- Alternatives: a conversation log (rejected: section 6 forbids prior conversation as hand-off, and transcripts are
  optional and off by default); a recomputed plan graph (rejected: must trace the actual stored graph).

## Decision: stale = recorded labels, plus a separate "behind the branch" fact
- Rationale: MG-364 labels are the durable statement of invalidation; a base that is not the current head is a fact of
  stored revisions, shown separately so it is not confused with a label.

## Decision: no reasoning text
- Rationale: S813 - stated explanations may not reflect how a result was produced; only the MG-455 summary is shown,
  under its heading and disclaimer.
