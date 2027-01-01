# Contract: `studio listen unblind` result files (MG-5012)

New option: `--save-as NAME` (parameter `save_as`).

| State in the key folder | Outcome | Exit |
|---|---|---|
| neither file | both written, `written: true` | 0 |
| both equal to this run | nothing written, `written: false` | 0 |
| one equal, other absent | the absent one written, `written: true` | 0 |
| either differs | `studio.output.exists`, names the differing file (results first), nothing written | 7 |
| bad NAME | `listen.usage`, before anything is read | 2 |
| `--overwrite` given | `listen.usage`, before anything is read, points to `--save-as` | 2 |
| a result file is one of the run's inputs | `studio.usage.output_is_input` (MG-4917) | 2 |
| a folder with a result file's name, or the existence check cannot answer | `listen.io`, nothing written | 3 |
| putting the set in place fails | `listen.io`, "no file was changed", nothing of this run left | 3 |

Refusal sentence (default, listed for the owner):
"<file> in the key folder already holds a different result; nothing was written. To keep this result as well, run again
with --save-as NAME (it writes results-NAME.csv and counts-NAME.json)."

Output additions: `"written"`, `"results_file"`, `"counts_file"`. All earlier fields and refusals unchanged.
