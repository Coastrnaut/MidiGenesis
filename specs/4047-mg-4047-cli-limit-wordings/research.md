# Research: MG-4047

## R1 Which words

- **Decision**: a table of short lower-case parts of the wordings on https://code.claude.com/docs/en/errors (read 2026-12-22 as markdown), and each full wording as a fixture line.
- **Rationale**: the page changes its endings often (it lists several "before version" forms); the parts before the `·` are stable.
- **Alternatives**: full wordings only (breaks with the next version); any text with "limit" (would take "Context limit reached" for a usage limit).

## R2 Order of the rules

- **Decision**: size limits of one request and throttles first (no limit), then model, credit, session, weekly, unknown; then throttle, login, overload; then the unknown error.
- **Rationale**: "Fable limit reached · continuing on Fable 5.1 uses usage credits" names a model and credits: other models can go on, so it is the model's. A spend limit's message may name the session limit that ran out first: it needs money, so it is credit.

## R3 Whose words count

- **Decision**: the text of the error result. When it only repeats the model's last text, or is empty, Claude Code's own message (model name `<synthetic>`) is read instead.
- **Rationale**: before, the last assistant text was read too, which could be a song.

## R4 The event

- **Decision**: `readingFromStream` of MG-3929 gives `rejected`, `rejectedType`, `rejectedResetsAt`. `five_hour` is session, `seven_day` weekly, `seven_day_opus` and `seven_day_sonnet` the model, `overage` credit. Another type leaves the kind to the words, else unknown.
- **Rationale**: one reader; the Agent SDK reference lists these types. Agreed with the agent of MG-3929 on 2026-12-22: the model types do not set the weekly stop of the shared reading.
- **Cost**: another run of the same model on the same login learns of the limit from its own first refused cell.

## R5 Reset time

- **Decision**: words are kept as written; seconds only from the event or from the old form "…|<seconds>". A session limit holds only when the time is within six hours after the attempt.
- **Rationale**: "3:45pm" has no zone. A session window is five hours; a wrong unit must not lock a folder for years.

## R6 Same unknown error

- **Decision**: a hash of the words without those that hold a digit; two in a row stop the run.
- **Rationale**: request ids, times and counts differ from send to send. The hash keeps the words out of the record; the raw stream in the attempt folder still has them.
- **Alternatives**: count all failures (would stop on two unrelated ones); compare the full text (a request id would hide the repeat).

## R7 A new code for each limit

- **Decision**: `factory.session_limit`, `factory.weekly_limit`, `factory.credit_limit`, `factory.model_limit`, `factory.login`, `factory.overload`, `factory.repeated_error`. `factory.spend_refusal` stays for a limit of unknown kind and for other spend and login refusals (API route).
- **Rationale**: the person must see which limit it was in the last line. Exit codes 4 and 5 are unchanged, so scripts that read exit codes keep working.
