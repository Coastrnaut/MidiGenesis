# Research: MG-221 Composer session UI

## Decision 1: A thin panel over the Qt-free coordinator

- **Decision**: all session logic stays in mg_core (MG-218): roles, merge, budgets, run log and re-staging. The panel
  only collects options, starts runs, shows results and forwards the user's decisions to the state.
- **Rationale**: the core stays the single source of behaviour and is covered by core tests. The GUI tests cover
  presentation, threading, consent and approval wiring.
- **Alternatives**: session logic in the GUI. This was rejected because it would duplicate the core and could not be
  checked in core-only builds.

## Decision 2: Background run with a future watcher

- **Decision**: each run goes through `QtConcurrent::run`, and the panel refreshes when the run finishes. Cancel uses
  the coordinator's atomic flag.
- **Rationale**: the studio stays responsive, and cancellation takes effect between role steps.
- **Alternatives**: running on the GUI thread, which blocks the studio; a job-manager job, which has no step-level
  cancellation of the coordinator.

## Decision 3: Consent through the existing MG-171 store, gate and prompter

- **Decision**: the panel uses the provider only when the user ticks the box, the provider is available and a consent
  grant exists or is given. It wraps the provider in `ConsentGatedProvider`. Tests inject a prompter, so no dialog is
  ever shown.
- **Rationale**: this follows the project rule (no silent remote use) and reuses the audited consent path.

## Sources

None external. The register maps MG-221 to "internal Qt presentation".
