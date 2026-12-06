# Quickstart (MG-767)

```text
midigenesis_ws create {project} --title auto
midigenesis_ws studio auto run --project {project} --brief tests/fixtures/r6/main/briefs/main-01.json --plan tests/fixtures/r6/main/songs/main-01.mgl --provider offline --arm loop --seed 1 --json
midigenesis_ws studio auto log --project {project} --run 1 --json
ctest --preset windows-msvc-release -R "^(cli\.r6_auto_run|cli\.r6_auto_exit_codes|cli\.r6_auto_batch|cli\.r6_auto_no_promote|governance\.r6_auto_dependency_direction)$"
```

Evidence: ctest logs and the transcripts the tests write under the build tree (tests/r6/autonomy/cli/).
