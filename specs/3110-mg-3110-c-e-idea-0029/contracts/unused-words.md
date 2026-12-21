# Contract: unused words

```text
note: no effect on this song: bagpipes, dark
note: no effect on this song: w1, ..., w12 and 5 more
```

- Text output: the line stands after the tempo note, only when there are unused words.
- `--json`: `"unused_words": ["bagpipes", "dark"]`, only when there are some; never shortened.
- The exit code does not change.
