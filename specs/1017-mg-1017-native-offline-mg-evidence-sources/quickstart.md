# Quickstart: validate MG-1017 (after MG-1013 is merged)

1. Configure with the research-tools option ON (MG-1013 default) and build `mg_evidence` through the build token.
2. Through the test token: `ctest --preset agent-ninja-release -R "^evidence\.r8_sources_" -j 4 --timeout 900`
   (7 tests). Expected: all pass; the equivalence test needs Python 3 (as the MG-663 tests do).
3. Manual: `mg_evidence sources check --paper-dir tests/evidence/sources/fixtures/recount --json` prints the golden
   table; adding `--public` on the privacy root prints 3 redactions.
4. Targeted: `^(governance|docs)\.` (citations governance tests unchanged and passing).
