# Quickstart: MG-1528

```sh
printf '\n\n\n\n\n\n\n\n' | midigenesis export-guided song.mgproj --dir out
ctest --preset agent-ninja-release -R "^backlog\.cap_0173\.ac07_cli_guided_export_matches_studio$"
```
Expected: the command asks 7 questions and the name, lists and writes the files; the test passes (two answer sets,
identical folders; the planted transcript without one question is caught).
