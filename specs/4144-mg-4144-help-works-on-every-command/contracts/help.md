# Contract: help and refusals

1. `--help` anywhere in the line, or `-h` that is no value: usage on standard output, nothing on the error channel, exit 0, no other effect.
2. The first word must be a known command (`midigenesis`, `midigenesis_ws`) or absent. An unknown one stays a wrong call with exit 2.
3. `midigenesis COMMAND [VERB ...] --help` prints a text that begins with `usage` and names `midigenesis COMMAND`.
4. `midigenesis recipes --help` names `status` too. `midigenesis_ws COMMAND --help` prints the usage of the program, of `album` or of `factory`.
5. `studio COMMAND --help` and `studio --help --json` print what they print today.
6. Wrong options of `lifecycle` end with exit 2:

| Case | Text on the error channel |
|---|---|
| unknown option | `error: unknown option --budgett for lifecycle run (did you mean --budget?) (run midigenesis lifecycle for the usage)` |
| no value | `error: option --cache needs a value (run midigenesis lifecycle for the usage)` |
| no options at all | `error: unknown option --dry-run for lifecycle cancel (it takes no options) (run midigenesis lifecycle for the usage)` |

## New text

| Where | Text |
|---|---|
| `midigenesis --help` | `midigenesis recipes list\|show\|validate\|compose\|status ...   (ready-made combinations of strategies; run: midigenesis recipes)` |
| `midigenesis --help` | `midigenesis nollm generate\|run ...   (songs made without a model, for comparisons; run: midigenesis nollm)` |
| a command without a line | `midigenesis NAME ...   (run: midigenesis NAME --help)` |
| `midigenesis_studio --help` | see below |

```text
usage: midigenesis_studio [--workspace FOLDER] [--shell NAME] [--monitor FOLDER]
  --workspace FOLDER   opens a song folder; it never makes one
  --shell NAME         classic starts the classic studio
  --monitor FOLDER     shows the runs in an experiment folder; opens no song
```

Exit codes of `--help` that change from 2 to 0: `adherence`, `envelope`, `judge`, `lanes`, `lifecycle` (without a verb), `listen`, `memory`, `mgl`, `nollm`, `recipes`, `revisions`, `seam-preview`, `target`,
`tension-rank`, `factory` followed by a verb; from 1 to 0: `review-stdio`; `experiment --help` from 2 or 3 to 0.
