# Contract: cli.flags_missing

Code `cli.flags_missing`, kind policy refused, from the studio (prepare, Send), the factory (start) and the command-line
builder. Messages:

- `Claude Code's --help does not list <flag>[, <flag>...], which this call needs; nothing was sent`
- `Claude Code's --help could not be read twice (<reason>) and no earlier help of this program is stored, so <flag>[, <flag>...], which this call needs, could not be confirmed; nothing was sent`

No other code changes. A call refused here starts no program other than the earlier `--version` and `--help`.
