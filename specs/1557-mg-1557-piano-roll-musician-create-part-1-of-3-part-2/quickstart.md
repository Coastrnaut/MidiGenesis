# Quickstart: MG-1557

After the shared build: `ctest --test-dir <build> -C Release -R "^backlog\.cap_0181\.ac01_engine_seed_sensitivity_reported$" -V`. Expected: "seed_note_check: OK", the planted rhythm-only engine gets the new note, the test-local copy of the old rule gives an empty note, and the list of built-in engines with the new note is printed.
