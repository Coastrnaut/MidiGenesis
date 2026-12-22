# Quickstart: MG-2830

Build `midigenesis_ws` through the build token, then:
`midigenesis_ws studio lab arm --arm A1 --prompt "<P001 text>" --prompt-id P001 --genre-hint ambient --tempo-hint 66 --seed 2026 --key-report --json`
Expect `result.key_report.denominator.total_ticks` equal to the sum of `result.key_report.tracks[*].ticks`.

Test: `ctest --preset agent-ninja-release -R "^cli\.(mg2830_p001_fsharp_joined|r6_lab_arm_minor_mode|r6_lab_arm_key_report)$"`.
