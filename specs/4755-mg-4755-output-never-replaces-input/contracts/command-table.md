# Contract: commands that take an output path

Read from the code at 9c3edf840f. "Closed" means this feature adds the comparison. Every command of the first
list that replaces an existing file is compared before it runs: each output with each input and with each other output.

## midigenesis

| Command | Outputs | Compared with | State |
|---|---|---|---|
| `mgl compile` | `--out`, `--project`, `--source-map` | plan, `--base`, each other, the backup | closed; `--project` over `--base` is in place on purpose, with a note |
| `mgl decompile` | `--out` | the song | closed |
| `mgl import` | `--out`, `--project` | the file, each other | closed |
| `mgl registers` | `--out` | plan (full names only before, so a hard link passed) | closed |
| `mgl patch`, `mgl fill` | `--out-plan`, `--out-project` | see MG-4759; in place on purpose | MG-4759 |
| `mgl format`, `mgl transitions` | `--out` | plan / both files | already safe |
| `generate` | `--out`, `--project`, `--fit-report` | `--fit-parent`, each other | closed |
| `preview` | `--out`, `--manifest`, `--fit-report` | `--pins`, `--fit-parent`, each other | closed |
| `pipeline` | `--out` | the pipeline file, `--project` (an input here) | closed |
| `occurrences join` | `--out` | `--trace`, `--before`, `--after` | closed |
| `midi-export --dialect` | `--out`, `--occurrences` | chart and each other before; now also both lineage files, `--keymap` and `--kit` | closed |
| `envelope pool` | `--out` | every envelope | closed |
| `envelope write` | `envelope.json` in `--dir` | `--draft` | closed; an older `envelope.json` is replaced as today |
| `campaign` | `campaign_report.json` in `--dir` | the campaign file | closed; files in its job folders are named by the program and replaced on a repeated run, as documented |
| `factory parity` | `--out` | `--status`, `--overrides`, `--reason-map`, `--prints`, `--expected` | closed; refuses a report inside a catalogue already |
| `factory post`, `deliver`, `from-cell`, `provenance`, `reprove`, `prompt`, `brief`, `pool`, `import`, `record init` | new files or folders | place a file only when the name is free, or refuse a folder that is not empty | already safe |
| `factory deliver` | `--index`, `--prints` | - | in place on purpose: both are read and extended |
| `factory rebuild`, `notes write` | the MIDI and `notes.txt` of a recorded song folder | refuses a chart that is the MIDI and any file changed since its record | in place on purpose |
| `factory plan`, `run` | a run folder | numbered attempt folders | new folders, no output option |
| `recipes compose` | `--out`, `--manifest` | `--file`, each other | closed |
| `suggest --batch`, `--score-batch` | `--out`, files in `--midi-dir` | every listed file and each other, the made `ID.mid` included | closed |
| `additive-compare` | files in `--out FOLDER` | reads no file | already safe |
| `render` (all forms), `export --out` (one file), `shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `song-from-source`, `chart-extract`, `chart-replace`, `chart-write`, `chart-morph`, `chart-import`, `lanes export`, `lanes album` | `--out`, `--out-b`, `--report` | every file they read | safe before; now through the shared comparison (`lanes` keeps its own) |
| `export --out --ports` | port files | input, `--routing` | MG-4754 |
| `occurrences lock`, `lock-check`, `join --by-position`, `factory` files, `target --out`, `midi-export --dir`, `seam-preview` | `--out`, `--dir` | refuse any existing file or a folder that is not empty | already safe |
| `lanes set`, `lanes remove` | the layout itself | - | in place on purpose |
| `lanes copy` | `--out` | refuses an existing file unless `--replace` | explicit yes, reported |
| `export --dir --replace` | a bundle folder | the input, when it lies inside the folder that would be removed | closed (FR-010); other files of the person in it: MG-4876 |
| `export --dir`, `av`, `batch` without it | a bundle folder | refuse an existing bundle; `av` and `batch` have no `--replace` | already safe |
| `export-guided` | a bundle folder | asks before it replaces (R278) | already safe |
| `listen package` | `--out` (trial clips, sheet), `--key` | every clip; an existing sheet or key is refused | closed; an older trial clip that is no input is replaced |
| `nollm generate`, `nollm run` | a folder | refuse a folder that is not empty | already safe |
| `mgl scaffold`, `schema`, `examples`, `coverage` | `--out` | read no file | an older file is replaced, as documented |
| `part-clip` | `NAME.mid`, `NAME.wav` in `--dir` | the song | closed (FR-011); an earlier file of that name is refused without `--overwrite` |

## midigenesis_ws

| Command | Outputs | Compared with | State |
|---|---|---|---|
| `export`, `candidate export`, `album export` | `--out`, `--dir` | refuse an existing target without `--overwrite`; never inside the workspace | already safe |
| `backup --into` | a new folder | refuses an existing copy | already safe |
| `import --into` | a song folder | refuses a folder that is not empty and a source inside it | already safe |
| `restore --into` | a song folder | makes a new song, never replaces one; never inside its backup or another song | already safe |
| `reimport` | the song's own store | refuses a MIDI file inside the song's folder | already safe |

## studio

| Command | Outputs | Compared with | State |
|---|---|---|---|
| commands with `--out`, `--report`, `--dir` that are not listed below | through one shared writer (`writeOutput`) | an existing file is refused without `--overwrite`; never inside the project | already safe |
| the same with `--overwrite` naming an input | | the song, every file an option names, the files of lists, the script | closed by MG-4917; a folder given as input is not compared file by file |
| `stats validate` | `--out`, `--record-out` | `--record`, each other, the files of `--reference-dir` | closed; own writer, an older file is replaced: the document is made to be made again (its contract, MG-905) |
| `theory fixtures generate`, `write-manifest` | files below `--out` | refuse existing files without `--overwrite`; `manifest.json` was not asked about | closed |
| `metrics cards` pages | pages in a folder | refuse existing pages without `--overwrite`; made from the program's own list | already safe |
| `listen` packet | a packet and a key folder | refuse a packet folder that is not empty and an existing key | already safe |
| `listen` results | `results.csv`, `counts.json` in the key folder | their earlier content, and what the command reads | closed by MG-4917: other content needs `--overwrite` |
| `audibility plan` | job folders below `--root` | their earlier content | closed by MG-4917: a file with other content is refused; an earlier plan is replaced by the next one |
| `range` variants | one `.mid` per variant below `--out`, in a folder named by the content of its source; `variants.tsv` | the table and every variant with other content are refused without `--overwrite`; the sources of the list | closed by MG-4917 |

## Edited in place on purpose

`mgl compile` (`--project` naming `--base`), `mgl patch` and `mgl fill` (`--out-plan` naming the plan, `--out-project` naming the project), `lanes set`, `lanes remove`, and the song
edits of `midigenesis_ws` and `studio` inside their project folder.

## Compared with research's table of runs (R278)

R278 ran 169 cases on an older drop. Its cases of an output over an input or over another output are the rows with a case number in
`tests/cli/output_never_input.tsv`; the port files (c101 to c103, c205) are in `tests/cli/export_ports_keep.cmake` and the pair of
`patch` and `fill` (c074, c076, c079, c081, c161, c162, c206 to c211) in `tests/cli/mgl_pair_together.cmake`.

| Difference | Explanation |
|---|---|
| `mgl registers`, `suggest --batch` were refused in R278 but are "closed" here | R278 typed the same name; they compared names as text, so a hard link passed |
| c065, c076, c081, c162 replaced the input and still do | editing in place on purpose; the backup is now named |
| c156 `lanes copy X --out X --replace` left the file alone | `--replace` is an explicit yes, and a copy of itself has the same content |
| `envelope pool`, `factory parity` and `envelope write` were not run by R278 | read here and closed |
| `part-clip`, `mgl transitions` are missing in R278 | they are newer than its drop |
| c144, c145 `campaign` replaces its own report and job files | as documented; only the campaign file itself is protected |
| `factory plan`, `run`, `post`, `deliver`, `reprove`, `rebuild`, `notes` were not read by R278 | read here, rows above |
| `experiment`, `lifecycle`, `revisions`, `memory` | write only inside their own store; no option names an output file |
