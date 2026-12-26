# Contract: results

## `proposals accept` in an atomic script
- `applied`: true; `revision`: the draft's new version; new field `decision`: "when the script commits". The field is absent everywhere else.
- The answer's `revision` and `content_hash` are the draft's, so the next line can refer to them.
- `proposal.state`: "accepted" in the line's result, because later lines of the script see it so.

## `proposals reject` in an atomic script
- `state`: "rejected"; new field `decision` as above.

## Refusals
- Target other than main: `studio.usage.script_branch`, "proposals are made for main; this atomic script works on '<target>'; nothing was changed".
- Decided earlier in the script: `studio.proposals.not_staged`, today's text.

## After the commit
- A record that can't be written: warning "the script was committed but the decision on proposal <id> could not be recorded: <code>".
