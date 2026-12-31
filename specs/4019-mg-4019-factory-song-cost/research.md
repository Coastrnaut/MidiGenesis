# Research: MG-4019

## R1 One source for the costs

- Decision: `acceptedCosts` also returns the list of attempts it priced (song, number, cost, at worst case, other route).
- Rationale: two pricings of the same folder would drift apart. The folder is read once more only for times, routes and failures.
- Alternatives: pricing in the new file (rejected: a second rule), a wider MG-1376 report (rejected: its text and JSON stay as they are).

## R2 When was a failed request sent?

- Finding: `bench.reached_model` false doesn't prove that nothing was sent. The runner sets it from the reply (model name or usage)
  when the route doesn't say it, so an API timeout has false as well (src/ai/factory/factory_run.cpp, `reachedModel`).
- Decision, in this order: `sent` in the record; state sending or uncertain, or a record that can't be read → possibly charged;
  `reached_model` true → sent; else sent unless the failure kind is always before sending. With `reached_model` false two more were
  not sent: the runner's refusal of a cancelled song (state `refused`, kind `cancelled`), which was before the start, and a failure of
  login, right or name without an HTTP status, which no provider answered. A failure without a readable kind is possibly charged.
- Rationale: a doubt counts as possibly charged. The group "refused before sending" stands only for what is certain.

## R3 Uncertain attempts whose failure kind says "before sending"

- Finding: the runner records a call that was stopped by Offline while it ran as state `uncertain` with kind `offline`. By its kind
  alone the tally would call it refused before sending.
- Decision: the caller may tell the tally that an attempt is uncertain. That wins over the kind.

## R4 Time summary

- Decision: nearest rank, place ceil(p/100 × n), at least 1. Whole numbers: `(p*n + 99) / 100`.
- Rationale: every shown time was measured. With few songs an interpolated p90 would be a made-up figure.

## R5 Unusual ends

- An attempt whose folder is gone has no time and no known route; its cost is the worst case (MG-4833, through MG-1376).
- A recovered reply has no end time, since its record never ended: the time is missing.
- A stored reply that is missing or changed (`incomplete`) is no kept song.

## R6 Song names in the tally

- Decision: the cell number. Titles may repeat and may be longer than the 200 bytes that a unit name may have.
