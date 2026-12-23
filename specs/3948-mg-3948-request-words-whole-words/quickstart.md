# Quickstart: MG-3948

Build `mg_core_tests`, `midigenesis_cli`, `midigenesis_ws`; run

`ctest --preset agent-ninja-release -R "^ai\.prompt_|prompt_key|mg3329|mg3385|mg3321|composer|cli\.prompt"`

Expected: all pass. By hand:

- `midigenesis generate --prompt "jazz in C sharp minor" --out a.mid` and the same in D minor: equal track lists.
- `midigenesis_ws compose DIR --brief old.json` with the brief of [contracts/reading.md](contracts/reading.md) without `reading`: the note.
