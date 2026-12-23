# Quickstart: check MG-4168

1. Build mg_evidence and its tests (Release, agent preset).
2. Run `ctest --test-dir build/windows-msvc-ninja -C Release -R "^(evidence\.history_title|evidence\.history_prov|backlog\.cap_0484a\.ac01_revision_history_tamper_evident)$"`.
3. Expected: all pass; `evidence.history_title` prints one line per planted case and "planted fault (the present filter):
   caught".
