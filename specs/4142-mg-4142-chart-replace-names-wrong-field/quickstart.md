# Quickstart: MG-4142

After the gate has ended (no `gate.lock`), one build of the needed targets through the token, then:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^cli\.(replace_errors|chart_replace|exit_codes|chart_legacy_reader)$"
```

Expected: `replace_errors: OK` with the new cases (e)-(m); the planted check (the old message text) is asserted absent in
each field case.
