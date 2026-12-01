# Research: MG-475 Agent result summaries

Sources: S854 (new, GitHub Docs: About pull request reviews), S813 (registered, Turpin et al.), S744 (registered,
Fowler: Event Sourcing), section 5 of the AutoCreator ("preserve rejected candidates by default").

## Decision: outcomes are decisions with their recorded reasons, kept on the record
- Rationale: S854 - reviews end in one of a few decisions (comment, approve, request changes) and review conversations
  stay in the timeline so the team can track feedback and decisions. The summary maps every output to accepted,
  rejected, revision requested, withdrawn or waiting, with the stored reason.
- Alternatives: free-text narrative written by a model (rejected: could invent reasons; S813).

## Decision: withdrawn = taken out of consideration without the person's decision, by a stored cause
- Rationale: superseded (MG-365 rebase), recorded conflict (MG-365), stale label (MG-364) and cancelled task (MG-357)
  are each a durable record with its own reason text.

## Decision: summary is a projection; the artifacts stay authoritative
- Rationale: S744 - views are derived from stored records; the summary references each artifact by hash and the test
  loads them all after summarizing.
