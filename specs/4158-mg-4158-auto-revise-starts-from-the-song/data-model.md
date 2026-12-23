# Data model: MG-4158

- **Start** (`mgl::Project`): plan (main's plan, equal to `--plan` in canonical form) and score (main's score: notes with
  their numbers, locks, region locks in metadata `locks.regions`, settings such as `pad_bass_guard`).
- **ArmRecord** (`midigenesis.r6.revision_arm.v1`): unchanged fields. `initial_distance` is now measured on the start.
  Round refusals gain `locked` (a candidate changes locked music) and `part_leak` (resample changed another part).
- **Draft version**: the best candidate's score; plan state, plan, detach reason and intent constraints of the start.
- **Command output** (`studio auto revise`): every field of today plus `start_revision` (the main version the run
  started from and the draft branch starts at).
