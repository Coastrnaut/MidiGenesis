# Quickstart: validating MG-1185

1. `ctest --preset windows-msvc-release -R "^governance\.no_round_wording(_planted)?$"` passes.
2. Planted fail: the planted live file with "see round9 notes" makes `--check` exit 1 and print the file, line 2 and
   `round9`; the allow-listed copy and the "round-trip" line pass.
3. Raise one value in a copy of the ratchet and run `--check --base HEAD`: exit 1 with "ratchet values only go down".
4. Lower the planted tree's live count by one: exit 0 and "ratchet can be lowered: tests 5 -> 4"; `--lower-ratchet`
   writes 4, and a second run prints no hint.
