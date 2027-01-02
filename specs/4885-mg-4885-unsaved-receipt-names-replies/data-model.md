# Data model: MG-4885

## Recovery note (`recovery.json`, schema mg.factory.recovery/1, existing)

| Field | Change | Rule |
|---|---|---|
| state, class, code, spend, receipt_refused, recovered_at, runner_pid, epoch | none | as MG-1373 |
| next_action | words | for a note that adopted no reply: common sentence, kept sentence (when `kept_files` is not empty), next step with cost |
| kept_files | new, list of strings | file names only, `reply.txt` first then `reply-N.txt` by N; only files that exist and can be read; empty list when none; absent on an adopted note |

The schema id does not change: the new field is optional and readers ignore unknown fields.

## Cell status (`cellStates`, `status.tsv`)

A cell whose record says "sending", with no note and no live runner: `next_action` is built by the same function from the same
folder. State and class stay `uncertain`.
