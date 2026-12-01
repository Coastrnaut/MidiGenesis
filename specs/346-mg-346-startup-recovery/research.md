# Research: MG-346 Startup recovery

## R1 Detect from durable markers, not from crash-time saving
- Decision: classify from records written during normal work (MG-343 session-start stage checkpoint, MG-345 close
  checkpoint, task states), never from anything written at crash time.
- Rationale: S649 (Registering for Application Recovery): a recovery callback may run when the app crashes or hangs,
  must keep pinging or be terminated, and the page advises saving temporary copies periodically during normal work;
  S648 (Application Recovery and Restart): the facility saves data and state before an unexpected exit and can restart
  the app. A hard kill or power loss runs no callback, so our recovery relies on what was already durable.
- Alternatives: registering a Windows recovery callback to write a "crashed" marker (rejected: not reliable for kills,
  and unneeded when the absence of a close marker is the signal).

## R2 Actions
- Decision: Recover (default, non-destructive), Open read-only, Export to a new file. Restore-as-new-workspace and the
  full recovery browser belong to later features.
- Rationale: section 5 item 5 (no destructive default).

## R3 No provider contact
- Decision: the scan and recover APIs take no provider or transport; pending request decisions are listed for MG-341's
  explicit choices.
