# Quickstart: MG-1019

Build through the token, then (test token): `ctest --preset agent-ninja-release -R
"^(governance\.r6_mgl_diag_registry_fresh|cli\.r8_corpus_registry_refusal|cli\.r6_mgl_diagnostics_explain|core\.r7_linux_build_part1|governance\.r6_mgl_grammar_fresh|governance\.r8_resources)" -j 4 --timeout 900`.
Expected: all pass; the refusal test reports 3 refused and 1 accepted.
