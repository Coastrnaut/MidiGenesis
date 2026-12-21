# Contract: refusals of MG-3810

| Command | Refused when | Exit | Code |
|---|---|---|---|
| `mg_evidence equiv run --entry Exx` | Exx is sealed | 7 | `evidence.refused.sealed` |
| `mg_evidence equiv run --runner-arg ARG` | ARG holds a sealed id as a whole word | 7 | `evidence.refused.sealed` |
| `mg_evidence run --entry <...>/prereg.md` | the prereg names a sealed entry as its entry | 7 | `evidence.refused.sealed` |
| the same | `prereg.md`, `run.py` or `fixtures.json` points to a sealed entry's analysis script | 7 | `evidence.refused.sealed` |
| both | the sealed list under `--root` is missing or damaged | 7 | `evidence.refused.sealed_list` |

At a refusal no process has started and no file or folder has been written.

Message: `refused: <what> <ids>; unsealing is an owner decision`. `<what>` is one of `equiv run names sealed entries`,
`--runner-arg names sealed entries`, `prereg <name> names as its entry the sealed entries`, `prereg <name> points to the
analysis of the sealed entries`. No path is printed.

`equiv run` gets no new option. `run` keeps `--status-records` and `--sealed-list` of MG-2084, which can only add ids.
All other output of both commands is unchanged.
