# Contract: `studio auto revise` (MG-2720, changed by MG-4158)

Flags unchanged: `--plan FILE --constraint FILE --arm located-repair|resample [--rounds 1..8] [--seed-base N] [--brief FILE]`.

| Case | Exit | Code |
|---|---|---|
| main has no plan | 5 | `studio.validation.revision_no_plan` |
| `--plan` is not main's plan | 5 | `studio.validation.revision_plan_mismatch` |
| located track missing in the plan; timeline disagrees | 5 | `studio.validation.revision_start_mismatch` |
| located track missing in the song (the plan has it) | 5 | `studio.validation.revision_bad_constraint` (unchanged code) |
| success | 0 | output adds `start_revision` (string, main's version the draft starts at) |

Guarantees on success: the draft branch starts at `start_revision`; its one version differs from it only in the located
part (located repair: the located bars; resample: the whole part); locks, locked notes, settings, constraints and the
plan state of `start_revision` are kept. Nothing is written on any refusal. When no round improved the song, the draft
branch is made at `start_revision` and gets no version of its own (it equals the start; `revision` is `start_revision`), so
there is nothing to merge; the record is in the output.

Core: `orch::runArm(RevisionArm, caseId, const mgl::Project& start, const LocatedConstraint&, const ArmOptions&)`;
error `revision.start_mismatch`; round refusals `locked`, `part_leak` besides the existing ones.
