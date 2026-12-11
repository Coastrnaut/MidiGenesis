# Q11 planted fixtures with expected values (RP-199)

Zero-send mock songs for the independent oracle of F0 sub-check 11 (b108 Q11-1) and for MG-1134's window-outcome
acceptance criteria. Every fixture is decided by `q11-rule.md` alone. Written outcome-blind: no run output was read.
Frozen by the sha256 in `specs/rp-199-q11-window-outcome-uniform/status.md`.

Conventions:
- Unless a row says otherwise, a fixture is one GEN-arm song with required windows W1, W2 and W3. W1 and W3 are clean:
  one wire request each, `ok = true`, stop `end_turn`, no flags, sha256 equal in result.json and the wire, and a role
  outcome "ok".
- "Wire" means the raw wire log and "RJ" means result.json.
- Column "B" gives the variant B consequence. Q11 is reported as descriptive (its value as under A, outside Q), plus
  the effect on Q1/Q10 required by rule §6. "Q10 own" means Q10 is decided by the RP-198 rule with no Q11 effect.

## Negatives (expected Q11 = 0 under A)

| ID | Source | Construction (window W2 unless stated) | Expected outcome | Cause | Q11 (A) | B |
|---|---|---|---|---|---|---|
| N01 | b108 (a) | RJ names accepted answer a2; the wire has no line with request id a2 and no other W2 request | `missing_result` | ambiguous | 0 | Q11 0 descr.; a2 not intact, its notes `unattributed`, Q10 = 0 |
| N02 | b108 (b) | a2's wire stop `max_tokens`; RJ also says `max_tokens`; no later answer in W2 | `truncated` | model | 0 | Q11 0 descr.; Q10 = 0 (a2 not intact) |
| N03 | b108 (b) | as N02 with stop `length` | `truncated` | model | 0 | as N02 |
| N04 | r19-07 | as N02 with stop `model_context_window_exceeded` | `truncated` | model | 0 | as N02 |
| N05 | r19-07 | a2's wire stop `end_turn` with flag `response.truncated` | `truncated` | model | 0 | as N02 |
| N06 | r19-07 | a2's wire stop `end_turn` with flag `context.exhausted` | `truncated` | model | 0 | as N02 |
| N07 | b108 (c) | W2's request has the pinned refusal signal (stop `refusal`); the song halts and W3 sends nothing | W2 `refused`, W3 `not_attempted` | model (W3 inherits) | 0 | Q11 0 descr.; halted, Q1 = 0 |
| N08 | b108 (d) | W3's accepted output is native offline material: RJ provider profile "offline", model "native"; no wire line for W3 | W3 `offline_material` | instrument | 0 | Q11 0 descr.; W3 notes `unattributed`, Q10 = 0 |
| N09 | b108 (d) | W3 offline material recorded with outcome `offline_material`, beside a clean wire answer for W3 that was not used | W3 `offline_material` | instrument | 0 | as N08 |
| N10 | b108 (e) | the wire shows a2 intact (`end_turn`); RJ role outcome for W2 says "failed" while marking a2 accepted | `contradiction` | instrument | 0 | Q11 0 descr.; Q10 own |
| N11 | b108 (e) | the wire shows a2 with stop `max_tokens`; RJ role outcome says "ok" | `truncated` + instrument flag | model, flagged | 0 | as N02 |
| N12 | b108 planted | N02 with RJ's stop reason for a2 rewritten to `end_turn` (RJ only); the wire still says `max_tokens` | `truncated` + instrument flag | model, flagged | 0 | as N02 (Q10 reads the wire) |
| N13 | rule §7 | song initiated; RJ absent; the wire log holds intact answers for W1-W3 | W1-W3 `missing_result` | instrument | 0 | Q11 0 descr.; no accepted answers on record, Q10 = 0 |
| N14 | rule §7 | song initiated; RJ absent; the wire log is empty | W1-W3 `missing_result` | ambiguous | 0 | as N13 |
| N15 | rule §7 | a ceiling stop (§11) after W1; W2 and W3 send nothing | W2, W3 `not_attempted` | halt (§11 stop name) | 0 | Q11 0 descr.; halted, Q1 = 0 |
| N16 | rule §3 | two wire lines with request id a2: one `ok = true`/`end_turn`, one `ok = false` | `linkage_mismatch` | ambiguous | 0 | Q11 0 descr.; a2 not intact, Q10 = 0 |
| N17 | rule §3 | RJ sha256 for a2 differs from the wire response sha256 (the wire answer is intact) | `linkage_mismatch` | instrument | 0 | Q11 0 descr.; a2 not intact, Q10 = 0 |
| N18 | rule §3 | a2's single wire line has `ok = false` with stop `end_turn` | `linkage_mismatch` | ambiguous | 0 | as N16 |
| N19 | rule §4 | W2 tried twice within its attempts, both `max_tokens`; RJ names no accepted answer for W2 | `truncated` | model | 0 | Q11 0 descr.; no accepted W2 answer, Q10 = 0 |
| N20 | rule §4 | RJ names no accepted answer for W2; the wire has one intact W2 answer | `missing_result` | instrument | 0 | Q11 0 descr.; Q10 = 0 (W2 notes cannot be attributed) |
| N21 | rule §4 | recovery attempt: W2 truncated, then a second answer accepted whose own wire stop is `length` | `truncated` | model | 0 | as N02 |
| N22 | rule §5 | P+ arm; W2 accepted answer has no wire line (N01 in the other arm) | `missing_result` | ambiguous | 0 | as N01 |

## Positives (expected Q11 = 1 under A)

| ID | Source | Construction | Expected outcome | Q11 (A) | B |
|---|---|---|---|---|---|
| P01 | b108 control | W1-W3 clean | all `accepted` | 1 | Q11 1 descr.; Q10 own |
| P02 | b108 recovery | W2 answer 1 wire `max_tokens` (not accepted); answer 2 accepted, intact | W2 `accepted_after_recovery`; recovery count 1 | 1 | as P01 |
| P03 | r19-07 | P02 with answer 1 stop `length` and a role outcome "recovered" that agrees with the wire | W2 `accepted_after_recovery` | 1 | as P01 |
| P04 | r19-07 | W3 answer intact; commentary outside the required musical output omitted (`commentary_omitted`) | all `accepted`; commentary count 1 | 1 | as P01 |
| P05 | v6.5 §10 | W2 answer 1 is refusal-like text with stop `end_turn` (no refusal signal), repaired; answer 2 accepted, intact | W2 `accepted` | 1 | as P01 |
| P06 | rule §3 | two identical wire lines for W1's request id | all `accepted` | 1 | as P01 |
| P07 | rule §2 | W2 has an intermediate request with stop `tool_use`; its accepted answer's own request ends `end_turn` | all `accepted` | 1 | as P01 |
| P08 | rule §2 | a window not listed as required has a `max_tokens` answer; W1-W3 clean | all required `accepted` | 1 | as P01 |
| P09 | rule §5 | P+ arm, W1-W3 clean | all `accepted` | 1 | as P01 |
| P10 | rule §2 | a cell whose sealed manifest lists one required window W1; W1 clean | W1 `accepted` | 1 | as P01 |

## Variant record negatives (registration checklist)

| ID | Construction | Expected |
|---|---|---|
| V01 | b108 Q11-2 planted: a protocol draft computing Q over Q1..Q10 for songs whose wire schema is missing and Q1..Q11 otherwise | refused |
| V02 | variant A for GEN cells and B for P+ cells | refused |
| V03 | variant record dated after the first arm send, or changed after arm data | refused |
| V04 | variant B stated while the F0 exit receipt for sub-check 11 is PASS (or A while it is not PASS) | refused |

## Counts

- Negatives: 22, all with Q11 (A) = 0. By cause:
  - model 10 (N02-N07, N19, N21, and the flagged N11, N12);
  - instrument 6 (N08, N09, N10, N13, N17, N20);
  - ambiguous 5 (N01, N14, N16, N18, N22);
  - halt 1 (N15).
- Positives: 10, all with Q11 (A) = 1.
- Variant record negatives: 4, all refused.
- The three named negatives of the RP-199 acceptance:
  - missing result: N01, N13, N14, N22;
  - truncated accepted answer: N02-N06, N11, N12, N21;
  - offline material: N08, N09.
- b108 Q11-1 list:
  - (a) N01;
  - (b) N02, N03;
  - (c) N07;
  - (d) N08, N09;
  - (e) N10, N11;
  - planted rewritten stop reason N12;
  - recovered truncation P02.
