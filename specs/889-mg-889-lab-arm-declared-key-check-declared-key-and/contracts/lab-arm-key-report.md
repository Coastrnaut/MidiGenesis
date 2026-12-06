# Contract: `studio lab arm --key-report`

```
midigenesis_ws studio lab arm --arm A0|A1|A2|A3|P-text|P-hint --prompt TEXT --seed N [--prompt-id ID]
    [--tempo-hint BPM] [--genre-hint G] [--budget N] [--out FILE.mid] [--key-report] --json
```

- Exit codes unchanged (0; 2 usage; 5 validation).
- With `--key-report`: the result gains `key_report` (data-model.md); every other member and the SMF bytes are those of
  the run without the option.
- Without it: output byte-identical to before MG-889.
- With `--replay`: the option is ignored.
