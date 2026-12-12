# Quickstart: validate MG-1062b

From the slot root, through the tokens (CLAUDE.md slot rules):

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Tests (`-DPOOL=test`): `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "motif_continuity|region_context|variant_jobs|r8_kit_regen_arms|r8_kit_ops_parity"`, then the regeneration area `core\.(edit|regen|selective)|cli\..*regen` and `^(governance|docs)\.`

Expected: `core.motif_continuity` prints the full-path conflict message (chord G, [63,66]), the control's pitch 62 and
`motif_continuity_check: OK`; the other tests pass as before.
