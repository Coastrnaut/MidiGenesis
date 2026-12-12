# Quickstart: MG-1281

Check QUIET; build through the build token; run through the test pool:
`ctest --preset agent-ninja-release -R "^(core\.r6_studio_mock_categories|core\.r6_studio_|cli\.r6_studio_provider|research\.r6_e1[45])" --timeout 900`
Expected: all pass; the new test prints `r6_studio_provider_check: OK categories`.
