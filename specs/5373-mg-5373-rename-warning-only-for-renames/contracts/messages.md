# Contract: the texts of MG-5373

Names are joined with a comma and a space.

## The warning (stderr, one line, before the first file is written; the exit code stays 0)

```text
warning: [mgl.compile.part_renamed] renamed or replaced: the base song has {missing names}, this plan has {new names} instead; the engine notes of {new names} are drawn again. --seed-keys position, used from the first compile on, keeps the notes when a part is renamed, not when parts are added in front, removed or moved.
```

## The help of `mgl compile` and the command guide

```text
[--seed-keys name|position] --seed-keys position keeps the notes when a part is renamed, not when parts are added
in front, removed or moved (default name)
```
