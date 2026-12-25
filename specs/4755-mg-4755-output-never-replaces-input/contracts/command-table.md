# Contract: commands that take an output path

Read from the code at 9c3edf840f. "Closed" means this feature adds the comparison.

## midigenesis

| Command | Outputs | Compared with | State |
|---|---|---|---|
| `mgl compile` | `--out`, `--project`, `--source-map` | plan, `--base`, each other | closed |
| `mgl decompile` | `--out` | the song | closed |
| `mgl import` | `--out`, `--project` | the file, each other | closed |
| `mgl registers` | `--out` | plan (full names only before, so a hard link passed) | closed |
| `mgl patch`, `mgl fill` | `--out-plan`, `--out-project` | see MG-4759; in place on purpose | MG-4759 |
| `mgl format`, `mgl transitions` | `--out` | plan / both files | already safe |
| `generate` | `--out`, `--project`, `--fit-report` | `--fit-parent`, each other | closed |
| `preview` | `--out`, `--manifest`, `--fit-report` | `--pins`, `--fit-parent`, each other | closed |
| `pipeline` | `--out` | the pipeline file, `--project` (an input here) | closed |
| `occurrences join` | `--out` | `--trace`, `--before`, `--after` | closed |
| `midi-export --dialect` | `--out`, `--occurrences` | chart and each other before; now also both lineage files | closed |
| `envelope pool` | `--out` | every envelope | closed |
| `recipes compose` | `--out`, `--manifest` | `--file`, each other | closed |
| `suggest --batch`, `--score-batch` | `--out`, files in `--midi-dir` | every listed file (full names only before) | closed |
| `render` (all forms), `export --out` (one file), `shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `song-from-source`, `chart-extract`, `chart-replace`, `chart-write`, `chart-morph`, `chart-import`, `lanes export`, `lanes album` | `--out`, `--out-b`, `--report` | every file they read | already safe |
| `export --out --ports` | port files | input, `--routing` | MG-4754 |
| `occurrences lock`, `lock-check`, `join --by-position`, `factory` files, `target --out`, `midi-export --dir`, `seam-preview` | `--out`, `--dir` | refuse any existing file or a folder that is not empty | already safe |
| `lanes set`, `lanes remove` | the layout itself | - | in place on purpose |
| `lanes copy` | `--out` | refuses an existing file unless `--replace` | explicit yes, reported |
| `export --dir`, `av`, `batch` with `--replace` | a bundle folder | refuses an existing folder unless `--replace`; an input that lies inside the replaced folder is not checked | reported |
| `part-clip` | files in `--dir` | nothing | group 18's work, reported |

## midigenesis_ws

| Command | Outputs | Compared with | State |
|---|---|---|---|
| `export`, `candidate export`, `album export` | `--out`, `--dir` | refuse an existing target without `--overwrite`; never inside the workspace | already safe |

## studio

| Command | Outputs | Compared with | State |
|---|---|---|---|
| every command with `--out`, `--report`, `--dir` | through one shared writer | an existing file is refused without `--overwrite`; never inside the project | already safe |
| the same with `--overwrite` naming an input | | not compared | explicit yes, reported |
| `range` variants | one `.mid` per variant below `--dir`, in a folder named by content | not compared | reported |

## Edited in place on purpose

`mgl patch` and `mgl fill` (`--out-plan` naming the plan, `--out-project` naming the project), `lanes set`, `lanes remove`, and the song
edits of `midigenesis_ws` and `studio` inside their project folder.
