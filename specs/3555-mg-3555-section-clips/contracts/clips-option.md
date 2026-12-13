# Contract: `--clips`

Accepted by `midi-export` (also with `--preview`) and by `studio export --format production`.

| Text | Meaning |
|---|---|
| `all` | one clip per section, in song order |
| `chorus` | the first section with that name |
| `chorus 2` | the second one; the numbered names are those that `all` gives |
| `hook=9-12` | bars 9 to 12, both included, under the name hook |

Items are separated by commas; spaces around an item are ignored. An item that is the name of a section is that section, also when it holds `=`.

| Case | Code | Exit of `midi-export` | Exit of `studio export` |
|---|---|---|---|
| empty text or empty item | none / `studio.usage.production_option` | 2 | 2 |
| with another format than production | `studio.usage.production_option` | - | 2 |
| unknown name, range outside the song, same clip twice, no sections | `production.clip_range` | 5 | as other refusals of the production export |

Files: `clips/<folder>/NN-<track>.mid`, listed under `clips[]` in `stems.json`, as decided before (MG-1040, MG-3481).

`midi-export` adds ` clips=N` at the end of its result line. `--preview` adds one line per clip at the end:

```text
clip "chorus 2" bars=9-12 files=4 folder=clips/chorus 2
```

Window: **File > Guided export...**, box "One folder of clips per section" (`exportSectionClips`).
