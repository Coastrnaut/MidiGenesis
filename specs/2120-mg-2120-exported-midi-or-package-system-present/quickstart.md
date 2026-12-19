# Quickstart: MG-2120

Build `mg_core_tests midigenesis midigenesis_studio_core mg_oracle_smf`, then:
```
ctest --preset agent-ninja-release -R "backlog\.cap_0503\.|ai_provenance|export_report|midi_export" --timeout 900
```
Expected: the four `backlog.cap_0503` tests pass; existing export tests keep their hashes.
