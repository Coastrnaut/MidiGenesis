# Research: MG-2635

## R1 How to find the saving version
- Decision: first-parent walk with `snapshotAt(parent)` comparing `revision.planState == Attached` and `planHash`.
- Rationale: the version record already stores the plan hash and state; no new storage.
- Alternatives: scanning the whole history (rejected: other branches and merges blur "the line that led here").

## R2 Operation
- Decision: `revisionMetadata(id).operation` ("create" or the change kind); "unknown" if unreadable.

## R3 Test vehicle
- Decision: a Qt test calling `wscli::run` in-process (as test_r6_studio_reproduce), with `import --seed` and
  `studio plan apply --base-revision`; no executables needed.
