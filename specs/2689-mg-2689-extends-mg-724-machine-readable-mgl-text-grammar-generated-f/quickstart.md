# Quickstart: MG-2689

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -j 8 -R "^(mgl\.model_reference_statements|test_mgl_schema|core\.plan_prompt_version_pinned|mgl\.served_guide_examples_lint_clean|core\.r6_mgl_grammar_conformance|governance\.r6_mgl_grammar_fresh)$"
```

Expected: for both reference texts 19 statement lines (14 `reference`, 5 `grammar_page`), the OK line, and the five existing tests unchanged.
See [contracts/check-output.md](contracts/check-output.md).
