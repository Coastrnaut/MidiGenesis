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
| an output names the other output or an input, also through another spelling or a link, or another letter case where the file system ignores it (amendment 002) | 2, before rendering |
| an input cannot be read | 4 |
| `audio.ab_loudness_unmeasurable` (names the side), `audio.ab_loudness_not_reached` | 6, nothing written |
| `audio.ab_target`: an output exists and is no ordinary file (a folder, a link), or its name ends in a working ending | 6, before rendering, nothing changed |
| `audio.ab_leftover`: the working name `<output>.old-part` or `<output>.new-part` is taken; it may be the only copy of an earlier file | 6, before rendering, nothing changed |
| a file cannot be written or put in place | 6, neither new file is left and earlier files are back; if one cannot be put back, the message says where it is now |

After success an earlier file is deleted. If that fails, the command still exits 0 and a `note:` line on the error output
names the place where the earlier file is kept.

`midigenesis render FILE --out FILE.wav` keeps its output and bytes.
