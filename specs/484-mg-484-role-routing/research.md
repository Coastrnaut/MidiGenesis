# Research: MG-484 Role routing

Sources: [docs/round3/research/mg-484-role-routing.md](../../docs/round3/research/mg-484-role-routing.md) (S400, S406).

## R1 Existing roles (inspected)
`builtinRoleProfiles()` in src/orchestration/role.cpp holds 20 profiles. `mayUseProvider` is false for revision_specialist, reviewer and coordinator. `RoleContext` already accepts a `ModelProvider*` and a model, so the dispatcher's lookup returns exactly that pointer.

## R2 No fallback at dispatch
**Decision**: missing or unavailable fails, with the reason recorded. No offline or remote substitution happens inside dispatch (clarification Q1).
**Rationale**: approved rule "A declined network request never silently chooses another remote provider", plus S400. Honesty: the record shows what really ran.

## R3 Model substitution
**Decision**: the request model is set to the profile's model. The record keeps the requested and reported models.
**Rationale**: the profile is the user's choice; a caller default must not override it silently.

## R4 Persistence
**Decision**: QSettings `routing/json` + `routing/version`. The workspace comes later. Invalid stored data loads as an empty table (default offline), so there is no partial application.
