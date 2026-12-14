# Proof D live protocol (MG-3592 US2)

This protocol authorizes no spending by itself. The live sends happen only when every precondition holds.

## Preconditions

1. Offline suite green: `proof_d: 24/24 cases, round_trip: 2/2, real_calls: 0` (`core.proof_d_cases`,
   `test_proof_d_cases`).
2. The pinned gate is green on the commit the studio is built from.
3. The PM GO is recorded (time and wording) in this file's run section below.
4. The four sentences are written down verbatim by the PM or the owner before the run (one per verb).

## Who sends

The owner in the studio, or a person the owner names later, after the captured checks, with the same preview and
consent (owner decision 91, relayed by the PM: "yes approve all as recommended"). The lead only prepares the project
and the sentences and builds the record. No agent session drives a send.

## Setup

Settings > AI > "Claude Code (subscription)": route chosen, program found (version shown), model pinned, five-hour
pause at 95% (the default; lower is allowed), proof run "proof D" (MG-3588 FR-018). Consent is asked at the first Send.
Step-by-step screens: docs/lab/engineering/proof-d-how-to-test.md.

## Per send

1. Start the verb with its recorded sentence on the prepared project.
2. In the send window, read the exact text, then enter both usage readings as Claude Code shows them (source
   `entered`, age shown). Readings are valid for 10 minutes and never after a send.
3. Press Send. The guard checks again at Send and immediately before the program starts.
4. Read the result; Apply or Discard (Ask has no Apply). Record nothing by hand: the call record is written by the
   studio.

## Stop and pause rules

- Stop: scope leak (any change outside the bound scope), unknown auth (`cli.api_key_source` or a preflight refusal),
  unknown or stale usage (`cli.usage.unknown`), weekly usage at or above 79% (`cli.usage.weekly_stop`) or any stricter
  guard the person configured. The remaining sends are not made; the record names the rule.
- Pause: five-hour usage at or above 95% (or the lower configured limit; `cli.usage.five_hour_pause`). Resume only after
  a new reading below the limit.
- A 429 rate limit or a spend refusal stops the protocol. No retry, no resend, no API or other provider fallback.
- Every started send counts, also when cancelled or failed. D's share is 4 of the durable 24-send proof budget (D 4,
  B 6, E 4, C 10), shared across projects and restarts and never reset. Captured cases cost zero.

## Record

After the last send (or a stop): `studio proof-d record --project <dir> --run <id>` writes out/proof-d/<id>/record.json
(gitignored) and prints the summary table. Commit only the summary and hashes to
docs/lab/engineering/reports/proof-d-record.md: never replies, transcripts, credentials, key or request-log files.

## Outside D

Codex's zero-call genre cause check is not part of proof D (ruling 9ede3ea1b item 6).

## Run section

(Filled in at the run: PM GO time and wording, the four sentences verbatim, the person who sent.)
