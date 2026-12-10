# Quickstart: MG-1078 validation (mock only)

From the slot root, through the build and test tokens:
1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Tests: same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^^(core\.auth_record^|core\.consent_policy_table^|test_real_validation_authz^|test_real_song_production)"`.

Expected: every case prints OK; `test_real_validation_authz` reports spy counts 0 for every dry run and refusal, 1 for the
planted send (and the check fails as designed), and no key or credential access.
Never run the tool against a real provider to validate this feature.
