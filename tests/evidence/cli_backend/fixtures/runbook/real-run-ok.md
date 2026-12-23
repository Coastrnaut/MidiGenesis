# Fixture (MG-3467): good mg_real_run lines

```text
mg_real_run aisong --preflight yes --provider claude --share research --out OUT
mg_real_run aisong --backend cli --provider claude --cli-program CLAUDE_EXE --cli-version VERSION \
  --usage-file USAGE.txt --usage-start 40 --out RUN_DIR
```
