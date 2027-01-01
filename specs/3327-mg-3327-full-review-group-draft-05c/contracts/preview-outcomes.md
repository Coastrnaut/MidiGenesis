# Contract: `studio preview outcomes`

```
midigenesis studio preview outcomes --input F --input F [...] [--seed N] [--json]
```

- 2..32 inputs, one `--input` for each. `.mgl` or `.json` files are plans, and `.mid` or `.midi` files are MIDI. The seed
  defaults to 1.
- `--input` is a list here: the parameter's type in the command catalog is `array`. This is the first command whose own `--input`
  repeats; for every other command a second `--input` is still refused with `studio.usage.repeated_option`.
- Output: an `mg.preview.outcomes/1` object (data-model.md), with keys sorted. Without `--json` its `text` is printed.
- Exit 0 for any set of labels. Exit 2 for `studio.usage.input` (count or extension). Exit 7 for a path into the sealed holdout.
- It writes no file, opens no workspace and makes no outbound connection.
