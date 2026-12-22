# Contract: `studio auto revise` (MG-2720, changed by MG-4158)

Flags unchanged: `--plan FILE --constraint FILE --arm located-repair|resample [--rounds 1..8] [--seed-base N] [--brief FILE]`.

| Case | Exit | Code |
|---|---|---|
| main has no plan | 5 | `studio.validation.revision_no_plan` |
| `--plan` is not main's plan | 5 | `studio.validation.revision_plan_mismatch` |
| located track missing in plan or song; timeline disagrees | 5 | `studio.validation.revision_start_mismatch` |
| success | 0 | output adds `start_revision` (string, main's version the draft starts at) |

Guarantees on success: the draft branch starts at `start_revision`; its one version differs from it only in the located
part (located repair: the located bars; resample: the whole part); locks, locked notes, settings, constraints and the
plan state of `start_revision` are kept. Nothing is written on any refusal.

Core: `orch::runArm(RevisionArm, caseId, const mgl::Project& start, const LocatedConstraint&, const ArmOptions&)`;
error `revision.start_mismatch`; round refusals `locked`, `part_leak` besides the existing ones.
