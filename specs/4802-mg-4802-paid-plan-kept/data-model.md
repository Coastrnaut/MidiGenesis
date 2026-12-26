# Data model: MG-4802

## Kept plan (file)

| Item | Value |
|---|---|
| Folder | `<folder of library.sqlite>/compose-plans/replies/` |
| Not used | `call-<ms>.txt`, `<ms>` = arrival in milliseconds since 1970 (UTC); a second file of the same millisecond is `call-<ms>-2.txt` |
| Used | the same name with `used-` in front |
| Content | the answer's bytes, nothing added |

States: *arrived* → *not used* (file written) → *used* (renamed when its song is in place) → *deleted* (by the person only). *Arrived* → *window only* when it was denied or the write failed.

## Collector of one Compose (`PlanAnswers`, in memory)

- `files`: paths written for this job, in order of arrival.
- `unsaved`: texts that are held in the window only.

`receive(text, refusedText)` returns false when a text could not be written; then no further request follows.

## Song made from a kept plan

`planProvenance` = `llm:claude kept plan (nondeterministic)`, `planNote` = `made from a kept plan; nothing was sent`.
