# Q11 rule v2: window outcome and wire linkage (RP-199, aligned to design v6.8)

Research input file for MG-1134 (window outcome acceptance criteria) and the independent oracle of F0 sub-check 11.
It is an input file, not a ledger edge. Sources: b98 part 4 §3 (verdict A), b108 §Q11 (Q11-1, Q11-2), b76 r19-07
Q11 row, b103 part 2 §4.1/§4.3, design v6.5 §6, §7, §10 and glossary. Written outcome-blind: no run output, cell
record or arm data was read. **v2 = `q11-rule.md` (v1, not edited) aligned to design v6.7/v6.8 on the b164 conflict C4
and advisory 10.5** (`agents-1210b/b164-v6.7-h1-readiness.md` §4); changes listed in `q9-q11-v2-changes.md`. This file
decides Q11 for design v6.8: its sha256 is the lock-block field "q11-rule hash" (design v6.8 §23a), so it is fixed at
H1, and a change after H1 is a new design. Cases: `q11-cases-v2.md`.

## 1. Scope

Q11 (route-appropriate model-answer integrity) holds for a song when the final answer of every required window reached
the harness through the route's wire schema unaltered and attributable to the model. It is decided only from the
song's `result.json` and its raw wire log. It never judges musical quality, and it does not replace Q1 (completion)
or Q10 (lineage).

## 2. Inputs

- **Required windows**: the windows the sealed route manifest lists as required for the cell's arm, in manifest order.
  A window absent from the manifest is not required and is never read for Q11.
- **result.json, per window**: window id; accepted answer id (or none); sha256 of the accepted response body; provider
  profile; model; the written window or role outcome (MG-1141 `role_outcomes`).
- **Wire log, per request**: request id; window id; `ok` (success); sha256 of the response body; normalised stop
  reason; usage; the flags `response.truncated` and `context.exhausted`.
- **Terminal stops**: the design v6.8 §11 stop list as written in the song's record.

**Normalised stop reason.** Failing values: `max_tokens`, `length`, `model_context_window_exceeded`, `refusal`. This
list is fixed in this file at H1. `refusal` means only the pinned API's refusal signal (stop_reason = "refusal" in the
API/SDK version pinned at H2, design v6.8 §10). Refusal-like text without that signal is not a refusal. Every other
value (for example `end_turn`, `tool_use`, `stop_sequence`, and any value the H2-pinned version adds) is non-failing.

## 3. Linkage test

1. **Deduplicate** wire lines by request id. Identical lines count once. Lines with the same request id that differ in
   `ok`, stop reason or response sha256 are **conflicting duplicates**.
2. An accepted answer is **linked** when exactly one wire request (after deduplication) has the accepted answer id as
   its request id and the same window id.
3. A linked answer is **intact** when that request has `ok = true`, a non-failing stop reason, neither flag set, and a
   response sha256 equal to the accepted response sha256 in result.json.

The wire log decides. result.json never overrides it: a result.json stop reason, flag or `ok` that disagrees with the
wire record is a contradiction (§4 step 6), or an instrument flag (§8) when an earlier step already fails the window.

## 4. Window outcomes (decided in this order; the first match wins)

| Step | Outcome | Condition |
|---|---|---|
| 1 | `not_attempted` | the song halted on a §11 terminal stop in an earlier window, or a stop not tied to a window, before this window sent any request |
| 2 | `offline_material` | result.json marks the window's output as offline or native (provider profile "offline", model "native", or outcome `offline_material`) |
| 3 | `refused` / `truncated` | the accepted answer's linked request (or, when the window has no accepted answer, its last wire request) has stop reason `refusal` (refused), or another failing stop reason or a flag (truncated) |
| 4 | `missing_result` | result.json is absent; or the window has no accepted answer; or the accepted answer has no wire line |
| 5 | `linkage_mismatch` | conflicting duplicates for the accepted answer's request id; or the linked request has `ok = false`; or a response sha256 mismatch |
| 6 | `contradiction` | a written window or role outcome, stop reason, flag or `ok` in result.json disagrees with the wire facts (for example "ok" where the wire shows a truncation stop, or "failed" for a window marked accepted) |
| 7 | `accepted_after_recovery` | the answer is intact, and an earlier answer in the same window, within the window's registered attempts, was truncated (a refused answer halts the song and is never recovered) |
| 8 | `accepted` | the answer is intact |

Passing outcomes: `accepted`, `accepted_after_recovery`. All other outcomes fail.

Notes:
- Offline material (step 2) fails whatever result.json says elsewhere. On the study route there is no offline fill
  (design v6.8 §2; b103 §4.1 fallback row), so its presence is always a defect.
- A truncated answer is never the accepted one. If it is the window's last answer, the window is `truncated` (step 3).
  Recovery requires a later answer that is itself linked and intact.
- `commentary_omitted` (commentary dropped outside the required musical output) is not an outcome. It is reported
  descriptively and never fails a window.
- Refusal-like text without the pinned signal goes to the answer-defect repair path (design v6.8 §10). The window is
  then decided on the repaired, accepted answer.

## 5. Q11 under variant A

Q11 = 1 iff every required window's outcome is `accepted` or `accepted_after_recovery`; otherwise Q11 = 0. Q = 1 iff
Q1..Q11 all hold. The same rule applies to every cell, both arms and every song.

## 6. Variant B

Design v6.8 §6 reads: "Q = 1 iff Q1..Q11 all hold, every cell (A); B (Q1..Q10, Q11 descriptive, every cell) iff the
F0 exit receipt for Q11's wire schema is not PASS; rule in H1, outcome in H2; never a per-song mix."

- The variant follows that rule mechanically from the F0 exit receipt for sub-check 11; the outcome is an H2 value
  ("the Q11 variant", design v6.8 §6). No one chooses it at discretion. It is never per song or per arm, and it is never
  switched after arm data. b108 Q11-2's "owner's dated words" branch is superseded by the design rule.
- Under B, Q11 is computed by §3-§4 and reported per arm as descriptive. It does not enter Q. Q1..Q10 keep their own
  rules unchanged: Q10 is `q10-rule-v2.md` with no variant-specific clause, and Q1 gives a halted song Q1 = 0.
- A protocol that computes Q over ten checks for some songs and eleven for others is refused at registration.
- v1's `q11-variant-record.md` template line "Q10 B-only clause in force" does not apply under v2; the record holds the
  variant, the receipt and the exposure fields only.

## 7. Missing evidence and halts

- **Study level**: if the candidate build's wire schema lacks a field the linkage test needs, F0 sub-check 11 is not
  PASS. Variant B then applies to every cell (§6). This is never decided per song.
- **Song level**: after a song is initiated, a missing result.json, a missing wire log or a missing accepted-answer
  wire line fails that song's required windows (`missing_result`). It is not "not estimable" (departure 2 below).
- **Halts**: any §11 terminal stop halts the song. Its remaining required windows are `not_attempted`, so Q11 = 0
  (and Q1 = 0). A pinned refusal signal is a terminal stop with no repair (design v6.8 §10, §11 content-refusal row).
  The refused window is `refused` and later windows are `not_attempted`.

## 8. Reporting and cause classes

Per song, the record holds the outcome of every required window, Q11, the recovery count and a `commentary_omitted`
count. Per arm, it holds counts by outcome.

Every failing window has a cause class under design v6.8 §7 (model-caused or instrument-caused; instrument = "NE5'
rebuilds from raw logs but the sidecar or a wire field disagrees or is missing"), aligned with `q10-rule-v2.md` §6:

- **model**: `refused` or `truncated` (step 3), the wire record being the evidence;
- **instrument**: `offline_material` (always; the study route has no offline fill and the offline window has no wire
  answer); `missing_result` when a wire line or the wire log is missing (a missing wire field, design v6.8 §7); and
  `missing_result`, `linkage_mismatch` or `contradiction` when the raw wire log holds an intact answer for the window
  that the record failed to carry, link or describe;
- **ambiguous** (reporting label): `missing_result`, `linkage_mismatch` or `contradiction` where the window's wire
  lines are present but hold no intact answer (for example conflicting duplicates, or `ok = false`); no wire line is
  missing and none proves an intact answer, so neither class's definition is met on its face.

For the three record outcomes the tests run in this order: a missing wire line or wire log gives instrument; else an
intact answer in the raw wire log gives instrument; else ambiguous. Conflicting duplicates and lines with `ok = false`
are never wire proof of an intact answer.

A window decided at step 3 whose result.json also disagrees with the wire (for example the planted rewritten stop
reason) keeps the class model and carries an **instrument flag**, reported only. `not_attempted` windows take the class
of the window that halted the song. After a §11 stop not tied to a window (for example a ceiling stop), they are
recorded with the reporting label **halt** and the §11 stop name.

Scoring, no-go and sensitivity (the labels `ambiguous`, instrument flag and `halt` are scoring and reporting classes
only):

- The primary keeps Q = 0 for every failing song.
- Pilot: design v6.8 §12 G2(b), the H1 cell "any instrument failure", applies as written: a pilot song with an
  instrument-caused Q11 window is no-go. This file adds no other no-go. An ambiguous window, an instrument flag and a
  halt label add none; a halt is counted only where design v6.8 already counts its stop (ceiling, deadline and F2
  stops in G2(a); a driver fault as Q = 0 plus a §17 count).
- The §18 instrument-excluded estimate is a sensitivity only. It excludes songs whose only failing checks are Q10 or
  Q11 failures classed instrument-caused or ambiguous (ambiguous counts as instrument for this sensitivity only).
  Model-caused and halted songs stay as failures.

## 9. Placement in the design

Design v6.8 §6 names this file, and its sha256 is the lock-block field "q11-rule hash" (§23a), filled at H1. This file
does not edit the design.

## 10. Departures and limits

1. The variant is set by the design-of-record rule (design v6.8 §6), not by b108's owner-words branch.
2. Song-level missing evidence fails the song instead of b87's "not estimable plus sensitivity" (r19-07). This is
   needed to keep one Q definition for every song (design v6.8 §6 "never a per-song mix").
3. Contradiction with the written role outcome (b108 (e)) also covers result.json stop reasons, flags and `ok` that
   disagree with the wire. This makes the planted rewritten-stop-reason case fail by rule.
4. Limit: "offline" is recognised from recorded fields and the wire link. Offline material that was given a forged
   wire line with a matching sha256 is outside what this rule can detect. The route test in MG-1134 has to make that
   impossible.
5. Limit: the failing stop-reason list is fixed in this file at H1 (§2). A stop value that the API/SDK version pinned at
   H2 adds is non-failing; a change to the list after H1 is a new design.
6. v1's variant-B Q10 clause (§6 of v1) is removed: design v6.8 §6 defines B as Q1..Q10 with Q11 descriptive and gives
   Q10 no variant-specific rule.
