# Data model: MG-873

## Fixture (bind)

`tests/ledger_cpp/expected/bind/<case>.txt`, UTF-8, LF:

```text
exit <code>
--- stdout
<normalized stdout>
--- stderr
<normalized stderr>
--- files
<relative path>=<sha256 | "name">   (sorted; .specify/ and __pycache__/ left out)
```

`name` marks a file created by the vendored Spec Kit step from its templates (spec.md, plan.md, tasks.md and other
files under the case's specs/ folder that mg_ledger does not write itself); `started.json` and `.autonomy/ledger.json`
always carry their hash (started.json with the new start time masked as `@NOW@`).

## Fixture (premerge planted)

`tests/r6/process/expected/<driver>/<case>.txt`, UTF-8, LF:

```text
exit <code>
<normalized stdout>
```

## Parity record row

case | driver | mg_ledger exit | Python exit | verdict (SAME / DIFF with resolution) | fixture (yes / no + reason)

## Guard state

Temporary entries for MG-873: none. Deleted-script list: + round6_bootstrap.py, speckit_feature.py, premerge_check.py,
baseline_check.py.
