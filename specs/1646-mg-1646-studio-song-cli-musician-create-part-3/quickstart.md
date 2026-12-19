# Quickstart

```text
midigenesis generate --preset house --tempo 90 --tempo 140 --out x.mid      -> exit 2, names --tempo, x.mid absent
midigenesis adherence song.mid --prompt a --prompt b                       -> exit 2, names --prompt
midigenesis_ws studio theory key --input s.mid --json --json               -> exit 2, studio.usage.repeated_option
midigenesis_ws library list --root A --root B                              -> no repeated-option refusal
ctest -R backlog.cap_0232.ac04_repeated_option_rule
```
