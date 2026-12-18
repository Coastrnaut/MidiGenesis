# Research: MG-3532

- **Decision**: a new table beside its check rather than extending tests/reliability/fault-map.tsv. **Rationale**: the
  fault map is the R8F40 library-fault map with fixed acceptance ids and review states, read by a C++ checker; adding
  guide sections and end-user rows would change its contract. **Alternatives**: extend the fault map (rejected: C++
  change and a different audience); guide-facts tables in each guide (rejected: only three guides have them, and the
  command-line and tool-server references are not guide-facts guides).
- **Decision**: read the test list with `ctest -N` in the build tree. **Rationale**: the same approach as the fault
  map check (tests/reliability/rel_fault_map.cpp); it sees exactly the registered names of this build.
  **Alternatives**: parse CMake files (rejected: misses generated names).
- **Decision**: guide headings matched as whole heading text. **Rationale**: a renamed section fails the check,
  which is the point of naming it.
- **Sources of paths**: the failure sections of docs/guides/troubleshooting.md (CLI errors, CLI exit codes, After a
  crash), ai-composer.md (Consent, Cost, Interrupted work, Resume after an interruption, Provider failover policy,
  Connection status and offline fallback, Provider resilience), professional.md (Recovery, Backups and restore,
  Fallback reasons), build.md (Composition campaigns), docs/cli/README.md (Locks) and docs/mcp/README.md (Grants and
  permissions, Running and limits, Supported revisions, Troubleshooting); then the registered test names matching
  crash, fault, cancel, pause, resume, recover, fallback, refus, stale, budget, consent, resend, kill, exit, unknown,
  missing, grant, quota.
- **Found open paths**: the piano roll's raster fallback is tested (test_render_fallback,
  core.pianoroll_render_fallback) but described in no guide section; the studio failing to start for missing DLLs or
  the platform plugin is described (troubleshooting) but held by no test (it is the owner's clean-machine check).
