# Quickstart: validating MG-483

```powershell
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "test_provider_profile|test_provider_profiles_store|test_provider_panel|test_provider_settings|core.provider_routing"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug -R core.provider_routing
```

Expected results:
- Identity: the same kind, origin and model give the same `pp_` ID across spellings; a different model gives a different ID.
- Refusals: keys (fake `sk-ant-...FAKE...`), e-mail addresses, paths, user info and secret-like JSON keys are refused with typed codes.
- Resolution: missing profiles are listed with kind, origin, model and the action text; offline always resolves.
- Settings: after choosing Claude with a model in the Models panel, the registry persists across restart and the settings file contains no key text.
