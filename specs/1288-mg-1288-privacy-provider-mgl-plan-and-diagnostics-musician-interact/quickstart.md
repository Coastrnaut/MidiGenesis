# Quickstart: MG-1288

    ctest --preset agent-ninja-release -R "backlog\.cap_0002\.|core\.(plan_editing|prompt_kit_plan|composer_brief)" -j 8 --timeout 900

Expected: `plan_unstated_tempo_check: OK` (no tempo or metre in the request for an unstated brief; stated values sent;
the registered client's text unchanged; the planted always-120-and-4/4 text fails) and the existing plan checks pass.
