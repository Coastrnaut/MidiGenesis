# MG-2341 planted fault

- Fault: cmdDiff (src/cli/mgl_cli.cpp) compared the raw input bytes instead of the canonical text (`canon[i] = *text;`).
- Build: midigenesis, rc 0 (one build with the other features' faults; independent tests).
- Result: cli.mg2341_mgl_diff failed: "spaces: exit 5, expected 0; stdout: - TEMPO 120 / + TEMPO 120 BPM / differ: 1 removed, 1 added".
- Restored with `git checkout`; rebuilt before the final runs.
