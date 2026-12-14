# Quickstart: MG-3577 (written, not run)

Compile (through the build token): `--target protect_writes_core_check`.
At the pinned gate: `ctest -R "core\.protect_writes_(tools|theme)"`, expecting `protect_writes_check: OK`.
- tools: builtin and in-app registries pass; a planted generate-class tool declared ProjectMutation is named; a planted
  host control registered as CandidateWrite is named.
- theme: a theme shared by two tracks in two sections lists four cells; cloning (LEAD, B) compiles to the same notes;
  replace_motif on the clone changes only LEAD's notes in B; refusals carry their codes.
