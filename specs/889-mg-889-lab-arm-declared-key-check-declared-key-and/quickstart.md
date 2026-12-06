# Quickstart: MG-889

After a Release build through the build token, from the slot root:

```
ctest --preset agent-ninja-release -R "^(cli\.r6_studio_lab_commands|cli\.r6_lab_arm_key_report)$"
```

Manual trace (offline):

```
midigenesis_ws studio lab arm --arm A1 --prompt "A slow piano reverie in D minor that rises to one hopeful climax and fades out" --prompt-id P001 --genre-hint ambient --tempo-hint 66 --seed 2026 --key-report --json
```

Expected: `key_report.declared` "D minor", a `notes_only` result, 12 histogram shares; trace.md records the three arms.
