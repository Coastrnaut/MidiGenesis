# Quickstart: checking MG-4389

No provider, no Claude Code; the built-in engines only.

1. Build `mg_core_tests` and `midigenesis_ws` in Release.
2. Run the new check of the stop record, `time_stop_check`, `full_song_check` and `compose_cli_check`: all green.
3. By hand: `midigenesis_ws create out/s --title S`, then `midigenesis_ws compose out/s --form A:16,B:16,C:16,D:16 --seed 7 --time-limit 1`. If the time was enough, take a longer form. Copy the line "continue it with" and run it. The song is complete; the first draft is still there.
4. The same line with `--seed 8` added: refused, exit 5, no new draft.
5. Compare the texts with [contracts/command.md](contracts/command.md).
6. Planted faults: one build each, taken back afterwards. A fault that turns no test red, or another one, is a finding.
