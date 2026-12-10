# Quickstart: MG-1059

Prerequisites: slot build of `agent-ninja-release` with MG-1030 and MG-1054 merged.

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b
   cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`.
2. Feature tests: ctest through the test token with `-R "^core\.regen_scope"` - expect `regen_scope_check: OK` and
   `regen scope oracle: OK`.
3. Parity: ctest `-R "edit|variant|regen|musical_baseline"` - same results as before the change.
4. Expected outcomes: SC-001..SC-006 of spec.md (planted change refused twice, stale acceptance refused with the head
   hash unchanged, equal seeds equal hashes, unknown engine refused).
