# Research: MG-3448

- **R1 Home.** Decision: `mg_repo_check`. It already has the registry, temporary test trees and portable file code.
  Rejected: a CMake script (slow on 25,000 files, no clean way to record opened files); extending the tool's shared file
  list (other checks rely on its exact output).
- **R2 Why no `git grep`.** A pathspec is the cause of the trap in AC-2, and git does not see run logs under `out`.
- **R3 Existing rules.** `tools/evidence/refusals.h` refuses the components `r6-holdout` and
  `MidiGenesis-holdout-backup` for mg_evidence arguments. It is not reused: it belongs to a program that can be
  switched off, and it also refuses paths that are not holdout. The name rule here is three lines.
- **R4 New subcommand.** No existing subcommand searches; `round-wording` only looks for fixed word lists.
