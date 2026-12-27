# Contract: `studio preview outcomes`

```
midigenesis studio preview outcomes --input F --input F [...] [--seed N] [--json]
```

- 2..32 inputs. `.mgl` or `.json` files are plans, and `.mid` or `.midi` files are MIDI. The seed defaults to 1.
- Output: an `mg.preview.outcomes/1` object (data-model.md), with keys sorted.
- Exit 0 for any set of labels. Exit 2 for `studio.usage.input` (count or extension) or `studio.usage.resolution`.
- It writes no file, opens no workspace and makes no outbound connection.
