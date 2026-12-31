# Quickstart: MG-5008

1. `ctest --preset agent-ninja-release -R "^cli\.(practice_run(_studio)?|range|proof_d_record|listen_.*)$"`: all pass.
2. By hand, in an empty folder with a plan `song.mgl` and any file `older.mid`:
   `midigenesis mgl compile song.mgl --out older.mid --dry-run` ends with 2, and `older.mid` is unchanged. See [contracts/practice-run.md](contracts/practice-run.md).
