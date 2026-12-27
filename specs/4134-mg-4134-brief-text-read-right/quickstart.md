# Quickstart: MG-4134

`ctest --preset agent-ninja-release -R "^(ai\.prompt_|cli\.request_reading|composer|mg3329|mg3385|cli\.prompt)"`: all pass.

By hand: `midigenesis generate --prompt "funk at one forty BPM" --read-back` reads 140 BPM; `--prompt "lo-fi beat without drums"
--read-back` names no stated drums and prints one "read-back note:" line; `--prompt "house at 120 bpm, no, 126" --out a.mid` is at 126 BPM
with the line "conflict: tempo 120 corrected to 126".
