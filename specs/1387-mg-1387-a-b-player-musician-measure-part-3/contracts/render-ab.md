# Contract: `midigenesis render A --ab B --out A.wav --out-b B.wav [--match-loudness]`

Output, one line per side and one for the pair:

```text
wrote A.wav side=A lufs_before=-18.21 gain_db=-3.40 lufs_after=-21.61
wrote B.wav side=B lufs_before=-21.60 gain_db=0.00 lufs_after=-21.60
loudness_match=on difference_lu=0.01
```

- A side that cannot be measured prints `none`; then `difference_lu=none`.
- Without `--match-loudness`: `gain_db=0.00` on both lines, `loudness_match=off`, files equal to a plain `render` of each side.

| Refusal | Exit |
|---|---|
| `--ab` without `--out-b`, or `--out-b` or `--match-loudness` without `--ab` | 2 |
| an output names the other output or an input | 2 |
| an input cannot be read | 4 |
| `audio.ab_loudness_unmeasurable` (names the side), `audio.ab_loudness_not_reached` | 6, nothing written |
| a file cannot be written | 6, neither new file is left |

`midigenesis render FILE --out FILE.wav` keeps its output and bytes.
