# Quickstart: MG-3329

Build `mg_core_tests midigenesis`; run `ctest --preset agent-ninja-release -R "^(backlog\.mg3329\.|cli\.mg3329\.|core\.prompt_key|cli\.prompt_tempo_|cli\.prompt_fields\.)"`.
Manual: `midigenesis generate --prompt "a lazy ninety beats a minute groove in D minor" --read-back` prints the lines of contracts/read-back-cli.md and writes no file.
Planted faults: drop the span of a stated tempo (ac01 fails); make an edit reset tempo to default (ac03 fails).
