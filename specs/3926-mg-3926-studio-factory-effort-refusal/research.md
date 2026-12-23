# Research: MG-3926

- **Decision**: one function in mg_qtsupport beside `FactoryCliRouteFacts`. **Rationale**: the factory host
  (midigenesis_ws) and the studio both already link it; it returns the error so each caller keeps its own error
  plumbing. **Alternative**: put it in mg_ai's factory (rejected: the Claude Code program description lives in
  mg_qtsupport).
- **Decision** (left out in the joint branch, 2026-12-23: MG-4116's `factoryProgramRefusal` is the one function): expose `factoryPanelRoutes` in studio_shell.h. **Rationale**: the test needs to call the panel's route
  resolver directly without driving the panel UI; it was file-local only by habit.
- **Decision**: check before the route facts are built. **Rationale**: nothing is written or sent before the refusal.
