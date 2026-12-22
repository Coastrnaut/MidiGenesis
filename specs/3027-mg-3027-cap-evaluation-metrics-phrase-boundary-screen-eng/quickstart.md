# Quickstart: MG-3027

1. Build `mg_core_tests` and `midigenesis` through the build token.
2. Run the CTest regex of [tasks.md](tasks.md); all pass.
3. `midigenesis analyze song.mid` shows `phrases` ([contract](contracts/phrase-report.md)); `midigenesis analyze song.mid --all` shows no `phrases` and is unchanged.
