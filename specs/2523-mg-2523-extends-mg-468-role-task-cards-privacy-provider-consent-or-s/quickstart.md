# Quickstart: MG-2523
Build `mg_core_tests`; run `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_250\.ac01|core\.agentviz_task_cards.*)$"`.
Expected `task_card_profile_name_check: OK`. See [contracts/task-card-profile.md](contracts/task-card-profile.md).
