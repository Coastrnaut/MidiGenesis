# Quickstart: MG-4844

Only stand-ins answer; nothing leaves the computer.

1. Build, through the token, the targets `mg_core_tests mg_studio_tests` of the preset `agent-ninja-release`.
2. Run: `ctest --preset agent-ninja-release -R "mg4844|mg4443|context_ai_actions|proof_e|mg4281|mg4379|ai_connection_e2e" -j 8 --timeout 900`.
3. Expected: after a change of the model the first press sends nothing and names the new model; the second press asks it.
4. By hand: connect a local model, mark bars, open Vary, connect Claude in the AI settings, go back to the window and press Create.

Codes and words: [contracts/named-model.md](contracts/named-model.md).
