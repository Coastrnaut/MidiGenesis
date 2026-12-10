# Quickstart: MG-1030 validation

Prerequisite: MG-1029 implemented on the branch. Tools and wrappers as MG-1029 quickstart.

1. Before: copy programs to `...\before-1030\`, write the manifest, save commands and member lists (mg_core, mg_mcp,
   mg_studio_cli).
2. `ctest --preset agent-ninja-release -R "governance\.r8_(module_edges|source_paths)" -j 4 --timeout 900` -> pass.
3. After units and moves: manifest compare `EQUAL`; member lists and normalised commands equal; baseline hashes equal.
4. Guards: `-R "seam|heldout|corpus_single_reader|never_promotes|dependency_direction|album_duplicates|validity"`
   pass.
5. Suites: `-R "^(cli|mcp|studio|governance|docs)\."` (test token) with only EBR-007 expected to fail.
6. Walkthrough notes present; every finding has a disposition; byte proof re-run after comment fixes.
