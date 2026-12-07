# Quickstart: validate MG-986

From the slot root, through the build token (CLAUDE.md slot rules):

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release & call exit %^errorlevel%"`
2. Tests: same wrapper with `ctest --preset agent-ninja-release -R "^(core\.r7_platform_seam|core\.r7_campaign_identity)$" --timeout 900`.
   Expected: `r7_platform_seam_check: OK` and `r7_campaign_identity_check: OK`.
3. No platform branch left: `grep -rn _WIN32 src/evolution` prints nothing.
4. Qt-free: the configure succeeds (mg_assert_qt_free) and `ctest ... -R "^governance\.qt_free_core$"` passes.
5. Linux (optional, when a GCC toolchain exists): configure a separate build dir outside the Windows trees with
   `-DMIDIGENESIS_BUILD_QT=OFF`, build `mg_platform` and `r7_platform_seam_check`, run the check.
