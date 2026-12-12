# Research: MG-3448

- **R1 Home.** Decision: `mg_repo_check`. It already has the registry, temporary test trees and portable file code.
  Rejected: a CMake script (slow on 25,000 files, no clean way to record opened files); extending the tool's shared file
  list (other checks rely on its exact output).
- **R2 File list.** The list comes from `git ls-files` without any path pattern; a pattern is the cause of the trap in
  AC-2. Changed after the code review on 2026-12-12: the first version walked the disk and would have read the ignored API
  key files in the main checkout's root.
- **R3 Existing rules.** `tools/evidence/refusals.h` refuses the components `r6-holdout` and
  `MidiGenesis-holdout-backup` for mg_evidence arguments. It is not reused: it belongs to a program that can be
  switched off, and it also refuses paths that are not holdout. The name rule here is three lines.
- **R4 New subcommand.** No existing subcommand searches; `round-wording` only looks for fixed word lists.
- **R5 Which checkout.** The repository's first commit must be in the history of the root. Folder or file names can be
  copied into another repository; the first commit cannot without its history.
- **R6 Key files.** The names are written in the source, not read from `.gitignore` at run time, so an edited or missing
  `.gitignore` cannot open the search. The self-test compares the two.
- **R7 Compile result (2026-12-12, Windows Release, MSVC, warnings as errors).** Commit `976d3ccd6`, target
  `mg_repo_check`: built and linked, exit 0, no warnings. Nobody has run the search or its self-test yet.
