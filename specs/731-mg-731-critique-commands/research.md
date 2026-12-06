# Research: MG-731
- Decision: the studio's critique of a revision = `orch::critique(CriticInput{score})` with default options. Rationale: the reviewer dashboard (src/orchestration/reviewer_dashboard.cpp) and the MG-374 citation check use exactly this input, so findings shown in the studio and cited by critique rounds equal the CLI report. Alternative: `criticInputFrom(snapshot)` with intent constraints (rejected: the studio panels do not pass constraints, so reports could differ).
- Decision: role critic = the same critic with the provider in its role context (existing commentary request, listening filter). Rationale: no new prompt and the findings stay measured. Alternative: a tool-loop role run (rejected: that is `role run`, MG-688; a critique proposes no change).
- Decision: records as workspace events. Rationale: same pattern as MG-688 proposal records; no schema migration.
- Basis: the critic's own contract (specs/216-mg-216-independent-critic/contracts/critic-api.md).
