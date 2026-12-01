# Research: MG-459 Session controls

New source S821 (NN/g, User Control and Freedom), plus the reused sources S398 (Visibility of system status), S622
(progress indicators) and S310 (Amershi et al., G9 support efficient correction, G17 global controls).

## R1 Exits that are always visible

- Decision: Pause, Resume and Cancel are always present. A disabled control states why it is disabled. Cancel has a
  confirmation whose default is "No", and it keeps finished work.
- Rationale: S821 calls for clear, clearly labeled exits so people can leave unwanted states and abandon tasks. Cancel
  is irreversible for the unfinished tasks, so it is confirmed. Finished results are kept so that cancelling never
  destroys work.
- Alternatives: hide unavailable controls (rejected: the person cannot tell why); no confirmation (rejected: the action
  cannot be undone for unfinished tasks).

## R2 Explicit resume after reopening

- Decision: a reopen marker closes the run gate. Only the person's Resume reopens it.
- Rationale: autocreator.md section 5 says there is no automatic network on reopen. A session that was running with no
  task in flight would otherwise continue by itself after a crash.
- Alternatives: rely on recoverAfterRestart only (rejected: it marks the session interrupted only when something
  moved).

## R3 Truthful status

- Decision: actual counts per task state and pending decisions as text. No percentage and no time estimate.
- Rationale: S398 and S622 recommend showing actual system status. The AutoCreator forbids invented progress or ETA.
