# Quickstart: validating MG-484

```powershell
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "test_role_routing|test_provider_profiles_store|test_provider_entrypoints|core.provider_routing|test_composer_session"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug; ctest --preset windows-msvc-core-debug -R core.provider_routing
```

Expected results:
- Precedence: task > role > default, and the source is reported.
- Offline-only roles refuse provider routes.
- Dispatch: only the chosen profile's mock receives the request, with the profile's model, and the record holds both models.
- Unavailable, missing or no provider: 0 sends, even with another remote mock available.
- Persistence: the table survives a restart with only role, task and profile IDs in settings.
