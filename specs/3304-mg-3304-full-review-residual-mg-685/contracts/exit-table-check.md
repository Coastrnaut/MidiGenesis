# Contract: studio_provider_exit_table_check

`mg_core_tests studio_provider_exit_table_check contract`
`mg_core_tests studio_provider_exit_table_check runs <fixtures dir> <scratch dir>`
`mg_core_tests studio_provider_exit_table_check census <src/cli/studio/studio_provider.cpp>`

Each prints `studio_provider_exit_table_check: OK <mode>` on success; on failure `defect: <text>` lines and a non-zero
exit. contract also prints `planted caught: studio.consent.required 8 -> 7`. runs prints one line per run
`run <name>: exit <n> code <code>` and `exits reached: 0 2 3 4 7 8 9 10`.
