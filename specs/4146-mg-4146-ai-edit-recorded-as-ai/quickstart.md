# Quickstart: MG-4146

Build (slot root): `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -P cmake/build_token.cmake -- cmake --build --preset
agent-ninja-release -j 5 --target mg_studio_tests midigenesis_studio_core -- -k 0`

Run: `ctest --preset agent-ninja-release -R "mg4146" -j 8 --timeout 900`

Expected: every slot of `test_mg4146_ai_authorship` passes: panel Apply and list Apply name the model and the roll marks the
new notes AI (AC-1); Create, chart repair and MCP chart patch name the model or `unknown-model` (AC-2); the export carries
the mark (AC-3); a variant-only song carries none (AC-4); old approvals read as model, person and unknown with the stored
records unchanged (AC-5). Planted faults (provider dropped; variants given a provider; the lookup reading AI work as the
person's; Create without provider) each make their slot fail; logs in the run folder named in tasks.md.
