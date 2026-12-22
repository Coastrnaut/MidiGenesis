# Quickstart: MG-1979

1. Build Release (agent build through the build token).
2. `ctest --preset agent-ninja-release -R "^(mgl\.crlf_compile_equal|core\.r6_mgl_version_corpus|mgl\.fix_.*|cli\.r6_mgl_validate_fix_json|cli\.mgl_validate.*)$"`
3. Expected: `mgl_crlf_compile_equal_check: OK` listing the plan count per form (at least 12) and the planted-diagnostic
   count (at least 8); the version corpus and validate tests unchanged.
