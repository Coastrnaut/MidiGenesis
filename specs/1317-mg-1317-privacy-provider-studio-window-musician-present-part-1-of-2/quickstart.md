# Quickstart: MG-1317 (part 1 of 2)

Re-run `cmake --preset windows-msvc-ninja` (new source and test files), build Release through the build token, then run
the targeted tests:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.cap_0031\.|core\.studio_disclosure$|core\.shell_start_screen$|test_provider_profiles_store$|test_provider_studio$|test_composer_session$|test_ai_connection_e2e$|test_start_screen$|test_provider_factory$)" -j 8 --timeout 900
```

Expected: every test passes; each backlog test also prints that its planted skip-the-step case was rejected. No test
opens a network connection: providers are `ai::ScriptedModelProvider`, settings are planted INI files in a
QTemporaryDir, the local offer uses a planted detection result.
