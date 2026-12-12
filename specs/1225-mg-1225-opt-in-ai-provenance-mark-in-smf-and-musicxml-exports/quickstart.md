# Quickstart: AI provenance mark

Build Release through the build token, then run
`ctest --preset agent-ninja-release -R "core\.ai_provenance_mark|cli\.studio_export_ai_provenance"`.
Expect `ai_provenance_mark_check: OK` and `studio_export_ai_provenance: OK`.
Manual: `midigenesis_studio_core studio export --input song.mgl --format mid --ai-provenance --out OUT --json` prints
`"marked": false` and `"reason": "no_model_written_version"` for a person-only song.
