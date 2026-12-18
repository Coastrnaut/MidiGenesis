# Research: MG-3670

## R1 The only difference between the delivered rule sets
- Decision: the unreadable-line rule (judge-400: >4 hold, 1-4 note; strict: any hold; warnings never hold, noted).
- Rationale: a line diff of the funk and industrial `judge.2026-12-16-before-strict.py` against `judge.py` (read only, not
  copied) changes only those lines in both profiles.
- Alternatives: separate profile tables per set (rejected: no other threshold changed).

## R2 Mapping harness "unreadable" to the product check
- Decision: product chart check error findings count as unreadable lines; warnings (uneven drum rows, short bars and
  other warnings) are the "fed back" list.
- Rationale: the product check is the single checker (Music F-1); the harness's builder problems were its predecessor.

## R3 Building under judge-400
- Decision: compile with the product compiler even when 1-4 errors are present; when it gives notes the song is built
  and the record says `built_with_errors: N`; when it refuses, `factory.build.failed`.
- Rationale: the harness built and delivered such songs; midi-export refuses them, so the record must say so.

## R4 Tuning
- Decision: the lowest note over GTL, GTR, GTW, GTS, CLEAN mapped by the harness TUNING table (33-40).
- Rationale: the industrial judge read the lowest guitar note the same way.
