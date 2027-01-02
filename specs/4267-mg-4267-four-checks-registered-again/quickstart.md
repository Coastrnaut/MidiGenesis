# Quickstart: MG-4267

From a built tree: `ctest --preset agent-ninja-release -R "^(governance\.daw_checklist_record|backlog\.mg_2738\..*|backlog\.cap_0517\.ac01_add_checker_research_ledger|backlog\.mg_3154\.ac01_(second_run_keeps_songs|runner_keeps_first_songs))$"`

Expected: 6 tests, all passed (CTest adds the setup test `evidence.r7_oracle_runner` for the last one).
