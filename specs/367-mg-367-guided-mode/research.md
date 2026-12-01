# Research: MG-367 Guided mode

Sources are recorded in `docs/research/sources.json` and the source register; the feature note is
`docs/round3/research/mg-367-guided-mode.md`.

## Decision 1: approval as the only path to canonical change

- **Decision**: In guided mode the session's target branch changes only through the person's patch approval, which is the
  MG-329 compare-and-commit of a stored MG-363 candidate. Ingestion and storage never write the target branch.
- **Rationale**: autocreator.md section 6 ("Guided: every plan and proposed change requires explicit approval"). S681
  (Parasuraman, Sheridan and Wickens 2000) separates decision selection from action implementation and lets each be
  automated to a different level; guided mode automates proposal generation but keeps both selection and
  implementation of a change with the person.
- **Alternatives**: auto-apply with undo (rejected: a canonical change would exist without approval).

## Decision 2: approve, reject, revise for plans and patches

- **Decision**: Three choices, all the person's; revise sends the task back to the queue.
- **Rationale**: S680 (Horvitz 1999), principle 9 (agent-user collaboration to refine results) and principle 7
  (minimizing the cost of poor guesses, including natural gestures for rejecting a service). The MG-357 lifecycle already
  reserves approve, reject and revise for the user.
- **Alternatives**: binary accept/reject (rejected: loses the refinement path).

## Decision 3: plan approval bound to a plan digest

- **Decision**: Approval names the SHA-256 of the canonical plan JSON; a changed plan needs a new approval.
- **Rationale**: an approval must refer to exactly what the person saw (MG-338 decisions name the version they produced).
- **Alternatives**: a boolean "plan approved" flag (rejected: silently survives plan changes).

## Decision 4: storage

- **Decision**: MG-338 decision record + `mode.decision` event (subject = session id) in one write; no migration.
- **Rationale**: decisions and events are the existing durable, append-only records; listing by subject is indexed.
- **Alternatives**: a new decisions-per-session table (rejected: migration for data the events already index).
