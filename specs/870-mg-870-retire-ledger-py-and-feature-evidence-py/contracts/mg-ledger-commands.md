# Contract: mg_ledger current, real, summary

All three accept the global `--root DIR` and honour `MG_LEDGER_PATH`, `MG_PLAN_PATH`, `MG_LEDGER_NOW`. A usage error
(missing or extra argument, unknown option) prints the usage on stderr and exits 2, as for the other commands.

## `mg_ledger current ID`

- Known id: sets top-level `current` to ID, saves (writer form, input newline form kept), prints nothing, exit 0.
- Unknown id: internal error as ledger.py (nothing on stdout, reason on stderr), exit 1, ledger unchanged.

## `mg_ledger real ID STATE [--note TEXT] [--evidence PATH] [--kind KIND]`

- KIND defaults to `real-audio-device`. Sets `real_validation.state`; `--note` sets the note; `--evidence` adds
  `{path (relative to the root), kind, sha256}` and replaces an earlier entry with the same path.
- A feature whose sub-gate is `not_applicable`, or an evidence path outside the root or missing: internal error
  (nothing on stdout), exit 1, nothing saved.
- Runs the validator on the result; an error naming ID prints `REFUSED ...` and exits 1 without saving; otherwise saves
  and exits 0. Exit codes and messages equal ledger.py on the pinned commit (fixtures).

## `mg_ledger summary`

Prints, read-only:

```text
current: <id>
planned, not appended: <first>..<last> (<n>); the lead appends them with `amend-round6`|`extend`   (only when any)
states: {<json.dumps(sort_keys) of state counts>}
real-validation: {<json.dumps(sort_keys) of real-validation state counts>}
```

Exit 0.

## Not ported

`init` and `amend-round4` (both refuse on the current ledger).
