# Research: MG-458 Milestone settings

Reused sources (docs/research/sources.json): S310 and S311 (Amershi et al. 2019 and the HAX toolkit), and S680 (Horvitz
1999). No new source was needed. The Parasuraman, Sheridan and Wickens (2000) levels-of-automation paper was looked up
(Crossref record for DOI 10.1109/3468.844354). Its abstract was not readable in this pass, so it is not relied on and
is not registered.

## R1 Explicit statements instead of a mode name

- Decision: every policy produces sentences that name what agents may do (stage on the named draft, within limits) and
  may not do (change main, ignore locks, contact a provider without consent, fall back silently). The applied version
  stores the same sentences.
- Rationale: S310/S311, guidelines G1 ("make clear what the system can do") and G17 ("provide global controls"): people
  set the AI's scope globally when they understand it. A mode name alone does not say where the agent writes.
- Alternatives: a mode label with help text (rejected: easy to misread, and nothing records what was agreed).

## R2 Future-only application

- Decision: tasks that have started producing an outcome (running, waiting for review, uncertain) keep the version they
  started under. Staging of their results follows that version.
- Rationale: S680 (Horvitz): mixed-initiative systems must respect the user's current agreement about who acts. Changing
  the rules under a running step would let an agent act beyond what was agreed when it started.
- Alternatives: refuse changes while tasks run (rejected: blocks the person); apply at once (rejected: acceptance).

## R3 Milestones before the run

- Decision: reuse MG-368 milestones (plan approved first, no task moved, partition of the plan). Offer a suggested split
  by stage.
- Rationale: one authority for milestones; the split follows the MG-358 dependency stages.
