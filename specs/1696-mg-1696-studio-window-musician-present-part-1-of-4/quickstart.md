# Quickstart: MG-1696 AC-1

Build (slot root, through the token): targets `mg_studio_tests` and the core shell check target.
Run: `ctest --preset agent-ninja-release -R "backlog\.cap_0247\.ac01|shell_simple" -j 8 --timeout 900`.
Expected: the fallback test passes offline; the intro of the af_rondo request is announced with both engine names; a
request without override shows no fallback line.
