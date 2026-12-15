# Research: the chart repair loop, completed (MG-3597)

1. **How much of F2 did F3 deliver?** Decision: the loop core (FR-010/011 of MG-3596). The remaining F2 points are the
   durable trail, the budget, revisions and their surfaces. Rationale: compared line by line with the design v2 F2 row
   and research proposal F2 (spec Context).
2. **Where to keep run records.** Decision: workspace events. Alternatives: the MG-339 request journal (needs an
   orchestration session and task; too heavy for a person's studio command), a file beside the project (the core does
   no file access).
3. **Budget unit.** Decision: bytes. Tokens and cost need a provider's counts (MG-485 ledger, a transport concern).
4. **Revision scope.** Decision: whole song, all lanes (plan decision 4); the block splice confines the text change.
5. **Pass allowance (L).** Decision: per lane, from the dialect's lane looseness plus 60 (`late=` is at most half a
   step). Alternative: the maximum over all lanes (the old F3 rule, too wide).
