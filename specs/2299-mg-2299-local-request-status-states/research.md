# Research: MG-2299 local request status states

## Decision 1: where the distinction is made
- **Decision**: in `connectionConsequence`/`ConnectionStatusMachine::failed`, keyed on the current provider kind
  (`ProviderKind::LocalCompatible`).
- **Rationale**: the machine already holds the chosen provider; every front end (studio indicator, wiring) uses it, so
  one change reaches the UI.
- **Alternatives**: a new failure kind from the local client (rejected: MG-062's client already reports Network,
  Timeout and Cancelled distinctly; the loss is only in the status mapping).

## Decision 2: cancelled is a mark, not a state
- **Decision**: a cancelled request keeps the connection state and sets `lastRequestCancelled`; the text gains
  " (last request cancelled)".
- **Rationale**: cancelling is the person's act; moving to offline would be wrong and would offer a needless Retry.
- **Alternatives**: a new `Cancelled` connection state (rejected: changes the state set every consumer switches on).

## Decision 3: remote providers unchanged
- **Decision**: Claude and compatible HTTPS keep Network/Timeout -> `network` and ignore Cancelled.
- **Rationale**: MG-590 is passed; its texts are asserted by existing tests.

## Decision 4: test name
- **Decision**: `backlog.r8_026.ac01` runs `mg_core_tests local_request_status_check`; it includes a planted
  "restored MG-062 mapping" comparison by asserting that the three texts are pairwise different and that the remote
  texts are the old ones.
