# Data Model: MG-4917

| What the command is given | Counts as input |
|---|---|
| the song (`--input`) | yes |
| an option or word that names an existing file, also each file of `NAME=FILE,FILE,...` and `FILE,FILE,...` | yes |
| the files that a list or a corpus manifest names, the `--request` file, the script and its transcript | yes |
| `--append` of `range gate` | no: it is added to |
| `--out`, `--plan-out`, `--labels-out`, `--json-out`, `--md`, `--cells`, `--transcript` | not for its own path; yes for another output of the same command |
| `--coverage` | `metrics batch` writes it: as in the row above; `range gate` reads it: yes |
| a folder; a list of files in one option with more than 32 KiB of text | no: a named limit |

| File under a fixed name | Same content | Other content |
|---|---|---|
| `results.csv`, `counts.json` of `listen unblind` | left alone | refused, also with `--overwrite` (MG-5012); never an input |
| variant of `range variants` | left alone | refused; replaced with `--overwrite`; never an input |
| `cell.json` and mix copies of `audibility plan` | left alone | refused |
| `plan.json`, `jobs.tsv` | left alone | an earlier plan is kept as `plan-earlier-N.json` or `jobs-earlier-N.tsv` and then replaced, and only replaced when nothing but the permit differs; a file that has not the form of a plan is refused |
