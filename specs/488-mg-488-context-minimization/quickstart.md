# Quickstart: validating MG-488

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_context_minimization|test_context_chain|test_privacy|test_privacy_payload|test_provider_factory|core.provider_routing"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R "core.provider_routing"
```

Expected results:
- Only the selected tracks and bars appear; private notes, metadata, the title and track names (by default) never appear.
- Wider context adds summaries only.
- Raw-media fixtures are refused with 0 adapter calls, and ordinary prompts pass.
