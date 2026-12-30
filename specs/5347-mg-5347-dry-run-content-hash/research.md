# Research: MG-5347

- Decision: commit into the scratch copy. Rationale: `edit hook`, `plan apply` and the private marks do so; the frame's hash is then right without
  any other change, and the refusals are the real ones. Alternative: only compute the hash of the new envelope; the frame would still name the old
  version, and a refusal would show up only in the real run.
- Decision: no version id in the result of a dry run. Rationale: MG-4123's contract says so, and the id would lead nowhere.
- Decision: nothing changes in the private marks' commands. Rationale: read in `studio_core.cpp`: the frame is filled after the command, from the
  scratch copy.
