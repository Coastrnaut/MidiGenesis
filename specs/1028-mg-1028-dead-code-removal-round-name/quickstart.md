# Quickstart: MG-1028 validation

Prerequisite: G6 merged into the branch (lead names the commit); slot configured with `cmake --preset
windows-msvc-ninja` through the build token.

1. Build the checker (from the slot root, through the token):
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake
   --build --preset agent-ninja-release --target mg_repo_check -j 8 & call exit %^errorlevel%"`
2. New checks (test pool token, `-DPOOL=test`): `ctest --preset agent-ninja-release -R
   "governance\.r8_repo_check_(round_names|subcommands)" -j 4 --timeout 900` -> 4 tests pass (2 checks, 2
   self-tests). Before the renames the real-tree name check fails, listing 14 files.
3. Behaviour unchanged: `ctest --preset agent-ninja-release -R "^(governance|docs|research)\." -j 4 --timeout 900`;
   expected failures only the four known round8/integ ones (r6_ledger_lint, r6_spec_frozen_at_gate,
   round6_migration, temp_leak).
4. Evidence: `name-map.tsv` rows resolve (old at base, new at head); every `deleted` caller-map row has 0 remaining
   callers by `git grep -n -w <name> -- . ':!out'`; `ninja -t commands` before/after differ only in mg_repo_check
   compile and link lines.
