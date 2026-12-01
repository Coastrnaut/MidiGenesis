# Research: MG-452 Plan editing

Sources: S810 (new, NN/g "Preventing User Errors: Avoiding Conscious Mistakes"), S310 (Amershi et al., Guidelines
for Human-AI Interaction), S680 (Horvitz, Principles of Mixed-Initiative User Interfaces). Notes in
docs/round3/research/mg-452-plan-editing.md.

## Decision: preview before commit, validate during editing
- Rationale: S810 recommends previewing the outcome of wide-scope actions and warning before errors are submitted;
  starting a task graph is wide-scope (it plans every task), so the editor validates and previews without storing.
- Alternatives: start immediately and let the person reject the plan afterwards (existing guided flow; kept, but the
  costlier path); modal confirmation only (rejected: S810 warns confirmations become habitual).

## Decision: durable append-only plan history with alternatives
- Rationale: S310 (support efficient correction and dismissal) and the Round 3 history rule (no rewriting) favour
  keeping every revision, rejection and alternative.
- Alternatives: a single mutable draft in the checkpoint bundle (rejected: no reject/alternative history, overwritten).

## Decision: storage as events + brief blobs keyed by the workspace id
- Rationale: same pattern as MG-380 named versions and MG-363 candidates; no schema migration; works with memory and
  SQLite stores.
- Alternatives: new tables (rejected: migration risk for a pre-session artefact).

## Decision: disabled kinds keep transitive ordering
- Rationale: removing a task must not let a later task start before what it implicitly waited for.
- Alternatives: drop edges with the task (rejected: may break the foundation-before-sections order).

## Decision: plan identity
- Rationale: plans need a stable id before any session exists; there is no plan id kind. The event id (evt_...) of the
  first revision is unique, minted once and never derived from names.
