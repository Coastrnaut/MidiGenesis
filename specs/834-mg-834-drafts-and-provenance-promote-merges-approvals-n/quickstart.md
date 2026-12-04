# Quickstart: MG-834 (R6-258)

```bash
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(gui\.r6_promote_merges_main_edits|core\.r6_approval_provenance|cli\.r6_compose_rounds_run)"
R6RX='^^(gui\.r6_promote_merges_main_edits^|core\.r6_approval_provenance^|cli\.r6_compose_rounds_run)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Manual check (offline): `midigenesis_ws create W --title T; midigenesis_ws compose W --rounds 2 --seed 7 --json` shows a
review stage with `jobs >= 1`, a draft branch, `rounds_run >= 1` and `critique_detail`.
