# R19-07: primary rubric and oracle cases, Q1-Q11 (b76)

Date: 2026-12-10 (EST). Doc-only research agent. Nothing was built, run, sent, sealed or spent. No RC1 outcome was
read. No existing file was edited. This is a case-level specification for the endpoint drafted in b87 (design v4). It
is a DRAFT input to the 400 USD design feature (RP-190, audit-proposed). It freezes nothing: the tables it names are
frozen later by hash under b87 §4.2 and §5.3.

## Item text

Steer §13.R3 §5 (steer.md at `origin/round8/integ` 6fad041ef, line 809): "R19-07 / A / M. Primary full-song guard
rubric: define binary qualification." Acceptance: "Each hard criterion unit, independent input, tolerance,
valid/invalid example and missing rule; no aesthetic composite." Dependency: H3; 0 USD. R19-20 (independent oracle
cases) is a duplicate of this item (b70 `part-5-7-8-9-11.md` §5.2 row 20).

Disposition: extend RP (RP-190). b70 part 5 row 07 (commit 631eb6157): "Part 4 §5 defines Q1-Q10; the planted pass and
fail cases are owed."

## What was done

1. Took the component list from b87 §5.2 (Q1-Q11, lines 526-581) and its checks (§5.3, lines 583-598), which carry b70
   part 4 §5 (lines 128-153) and add Q11.
2. Added 13.R5 §4's qualifications (steer.md line 2002-2005): define tail silence and end-of-track, role mapping
   independent of track names, overlap separate from note lifecycle, empty song fails, Q9 as a scoped leakage check,
   Q10 origin classes.
3. For each component wrote: unit, independent input, rule and tolerance, a valid example, planted invalid examples,
   and the missing or not-estimable rule. Where a value is not decided, the cell says "proposed" or "open" and names
   who decides. No number here is an outcome.

## Shared definitions

- **Unit:** one started song (one cell: brief, arm, seed). Every component is 0/1 per song. Q = 1 only if every
  component is 1 (b87 §5.2 line 528). There is no weight and no composite score.
- **Independent inputs:** (a) the exported `.mid` as kept, (b) the final wire log deduplicated by request `id`, (c) the
  end record and `result.json`, (d) the sealed brief record with its frozen Q7 and Q8 tables (b87 lines 430-433). The
  oracle never calls the product reader, validator, compiler or ingest (b87 line 535). Q1, Q2, Q10 and the Q11 core
  read product-written logs and are marked product-dependent (b87 lines 534-546).
- **Bar arithmetic (proposed):** PPQ is read from the SMF header by the oracle. The form is 4/4, so one bar is
  `4 x PPQ` ticks and the song end is `E = 32 x 4 x PPQ`. Section boundaries come from the brief record's pattern
  (2-3 sections of 8 or 16 bars, b87 line 295), never from markers the product writes.
- **Note events (SMF convention):** a note-on with velocity 0 is a note-off. A note is a matched note-on/note-off pair
  on the same channel and pitch.
- **Global missing rule (b87 §5.2 lines 528-532 and §6.3 lines 670-684):** an unstarted administrative row is missing,
  not 0. A started run with a missing or unreadable `result.json` or wire log is Q = 0 through Q1. An oracle crash is
  never scored: the oracle is fixed and rerun on the kept files (proposed; the kept files make this possible, b87 §10).
  Q11 alone has a "not estimable" state (below).

## Component cases

| Id | Rule and tolerance | Valid example (passes) | Planted invalid examples (must fail) | Missing / not estimable |
|---|---|---|---|---|
| Q1 Run completed | Wire log has a normal end record; no request left `uncertain`; no model-side ceiling stop (classifier b87 §6.7, §3.2). Tolerance: none. | Clean log ending in the normal end record, every request resolved. | (a) log truncated mid-line; (b) last request `uncertain`; (c) ceiling-stop end record; (d) duplicate request lines that hide an unresolved one (b87 line 534 adds truncation and duplicate-line fixtures). | Missing or unreadable log or end record on a started run: Q1 = 0. |
| Q2 One export, hash matches | Exactly one `.mid` in the cell's final folder; sha256 recomputed equals the recorded value and the index row. | One file, matching hash. | (a) two `.mid` files; (b) one byte changed after recording; (c) index row points to another file; (d) no file. | No file on a started run: 0. |
| Q3 Independent SMF parse | MG-1037/1038 SMF oracle parses format, track count, PPQ, end-of-track per track, no malformed or truncated events (b87 line 539). | A format-1 file written by a second tool with correct chunk lengths. | (a) wrong `MTrk` length; (b) missing end-of-track; (c) running-status error; (d) zero-length file. | Not applicable: unparseable is 0. If MG-1037/1038 is not pinned (b87 E18, line 974), the study is blocked, not the song. |
| Q4 Tempo and meter | Exactly one tempo event, at tick 0, with microseconds per quarter `u` such that `abs(u - 60,000,000 / T) < 1` for brief tempo `T` (proposed: accepts floor or round of the exact value, because the product's rounding function is not stated). Exactly one time signature, 4/4, at tick 0. | T = 128: `u` = 468750 (exact). | (a) second tempo event later; (b) `u` off by 2 or more; (c) 3/4 at tick 0; (d) 4/4 at tick 0 plus a later 4/4 (the "no other" rule; open whether a repeated identical signature should fail; proposed: fail, as b87 says "no other"). | Not applicable. |
| Q5 Length | Last note-off tick at or before `E`; at least one onset inside the last section; no channel event after `E`. End-of-track: proposed at or after the last event and at or before `E + 4 x PPQ` (one bar of tail allowed for meta events only). Silence inside the 32 bars is allowed. | Final note ends exactly at `E`; end-of-track at `E`. | (a) a note-off at `E + 1`; (b) last section has no onset; (c) a controller event after `E`; (d) end-of-track 8 bars after `E`; (e) song of 24 bars. | Not applicable. |
| Q6 Required parts present | Each of the brief's 4 roles maps to a non-empty track; drums on MIDI channel 10 (status nibble 9). Role mapping: proposed by the brief preset's fixed track order and channel assignment in the sealed brief record; track names only as a cross-check (13.R5 asks for name-independence where possible). Empty song fails here. | 4 tracks, each with notes, drums on channel 10. | (a) bass track with no notes; (b) drums on channel 1; (c) only 3 tracks; (d) all notes on one track; (e) empty song. | Not applicable. |
| Q7 Section coverage | Every role that the frozen requirement table marks required in a section has at least one note onset inside that section's tick range. Optional rests do not fail (13.R5). | Lead silent in an intro where the table marks it optional. | (a) bass absent from a section marked required; (b) onset placed one tick before the section start only. | If the requirement table is not frozen by hash before the pilot, the study is blocked (b87 §12 item 4, line 997). |
| Q8 Hard ranges and note lifecycle | (i) every pitch inside the role's frozen range table (inclusive); (ii) velocity 1-127 on every note-on that starts a note; (iii) duration > 0; (iv) lifecycle: every note-on has a matching note-off; (v) overlap: no second note-on of the same pitch and channel while that pitch sounds. (iv) and (v) are separate checks (13.R5: overlap is not the same as stuck notes). | Bass E1-G3 inside a table range of E1-G3. | (a) one pitch a semitone outside the range; (b) note-on with no note-off; (c) zero-length note; (d) two overlapping same-pitch notes on one track. | As Q7 for the range table. |
| Q9 Scoped leakage check | Not a proof of "no copied material" (13.R5). Inputs: the MG-060 reference and the dev fixtures only, plus the empty-start and no-reference-injection route checks (b87 §2.6). Rule: open. It must fix n-gram length, transposition handling, rhythm handling, denominator and a false-positive control before the pilot. | A planted original song that shares a common four-chord progression with the reference passes. | (a) one reference track copied whole; (b) the same track transposed by 2 semitones (fails only if transposition is in the rule); (c) a reference melody with rhythm changed (fails only if rhythm-free matching is in the rule). | Blocked if the threshold is not frozen by hash (b87 line 592). Gap: b87 Q9 wording (line 545) still says "No reference or protected material"; 13.R5 asks for "scoped leakage check" wording. |
| Q10 Provenance | Each exported note maps to an accepted answer in this run through the oracle's own reader of `mg.role.result/1` answers (b87 line 546). Proposed origin classes (13.R5): `model_direct`, `model_selected_tool`, `deterministic_compile`, `autonomous_fallback`. The first three pass; `autonomous_fallback` or an unmapped note fails. Shares per arm are reported. | Every note maps to a window's accepted answer after deterministic MGL compile. | (a) a native-filled bar; (b) one note added after export; (c) a note from a rejected answer; (d) a fallback-material window. | If the build cannot prove lineage, the study is blocked (13.R5). Gap: b87 has no origin classes yet. With the read-only tool set (b87 option A) no tool emits notes, so `model_selected_tool` is empty; with a generation set it is the treatment and must pass. |
| Q11 All parts model-written | As b87 lines 550-577: core on wire facts per window's accepted answer (`ok: true`; `stop_reason` not in {`max_tokens`, `length`, `model_context_window_exceeded`, `refusal`}; no `response.truncated` or `context.exhausted`); product flags (MG-1141 `role_outcomes`) only as a cross-check. | Clean control; a truncated response later recovered in the same window. | b81 T16-style set as adapted in b87 line 586: truncated accepted answer (paths A and B); `offline_material`; flag/wire disagreement. `commentary_omitted` passes. | Not estimable (not 0) when a needed wire field is absent: build level gives Q on Q1-Q10 by a dated deviation; song level flags the song and adds a sensitivity (b87 lines 563-574). |

## Checks on the rubric as a whole

- **No aesthetic composite:** in-key share, density, harmony, novelty and metric guards stay out (b87 line 579). This
  file adds none.
- **Second implementation:** hand-computed goldens for Q4-Q8 and Q10 (b87 line 590). The valid and invalid examples
  above are the minimum planted set: 11 valid controls and 42 invalid cases (Q1 4, Q2 4, Q3 4, Q4 4, Q5 5, Q6 5, Q7 2,
  Q8 4, Q9 3, Q10 4, Q11 3 groups).
- **Agreement table:** oracle against the product validator, disagreements listed, never resolved by the product
  (b87 line 591).
- **Freezing:** Q7 and Q8 tables and the Q9 rule frozen by hash by someone with no access to pilot or arm data (b87
  line 592).

## Open decisions this file does not take

| Point | Proposed here | Who decides |
|---|---|---|
| Q4 rounding tolerance | `abs(u - 60e6/T) < 1` | research proposal; engineering confirms the product's rounding |
| Q4 repeated identical time signature | fail | research, at freeze |
| Q5 end-of-track tail | up to one bar after `E`, meta events only | research, at freeze |
| Q6 role mapping | brief preset track order plus channel | research with engineering (route writes tracks) |
| Q9 rule (n, transposition, rhythm, denominator, false-positive control) | open | research, frozen by hash; wording change to "scoped leakage check" goes into the next design revision |
| Q10 origin classes | four classes as 13.R5 | owner via the design revision; engineering confirms lineage fields (b87 E10, line 966) |

## Sources

- steer.md at `origin/round8/integ` 6fad041ef: line 809 (R19-07 row); lines 2002-2005 (13.R5 §4 Q1-Q10 counter).
- `b87-study400-design-v4.md` at 96bdb808e: lines 293-298 (§2.7 form), 430-433 (tables), 526-598 (§5.2, §5.3),
  670-684 (§6.3), 945-951 (NE5''), 966 (E10), 974 (E18), 997 (§12 item 4).
- `b70/part-4-study400-verdict.md` at 631eb6157: §5 lines 128-153.
- `b70/part-5-7-8-9-11.md` at 631eb6157: §5.2 rows 07 and 20.
- `b81-mg1141-1142-acceptance.md` (Q11 cross-check source, as cited by b87).

## Acceptance check

| Acceptance words | Met? |
|---|---|
| each hard criterion: unit | Yes (one started song, 0/1). |
| independent input | Yes, per component, with product-dependence marked for Q1, Q2, Q10, Q11. |
| tolerance | Yes for Q1-Q8, Q11 (some marked proposed). No for Q9 (open by design until frozen). |
| valid/invalid example | Yes, 11 valid controls and 42 planted invalid cases, as text specs. |
| missing rule | Yes, global plus per component. |
| no aesthetic composite | Yes. |

Result: **partial**. The case specification is complete for 10 of 11 components. Q9's rule is open, Q10's origin
classes are not yet in the design text, and no fixture file exists. Building the oracle and its fixtures is engineering
work (NE5'', b87 line 945); research writes the expected values.

## What remains after T6

- Fold the Q9 wording and the Q10 origin classes into the next design revision (they need no outcome, so they can land
  before T6 in the design lane; listed here because the design freeze is after T6).
- Write the expected-value table for each planted fixture once engineering names the fixture files (NE5'').
- Freeze Q7, Q8 and Q9 by hash under b87 §4.2.
- Merge target: T9 (b70 part 5 §9.3).
