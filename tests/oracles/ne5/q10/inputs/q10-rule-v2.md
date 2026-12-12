# Q10 rule v2: note lineage, independent multiset and failure cause (RP-198, aligned to design v6.8)

Research input file for the 400 USD study design (design v6.8 §6, §7) and for engineering (MG-1149, B3 NE5'; MG-1134
sidecar AC). Input file only, not a ledger edge. Doc-only, 2026-12-10 (EST), research/paper. Outcome-blind: no run
output, cells file, MidiGenesis-out folder or rulings file read; nothing built, run, sent or spent. **v2 = `q10-rule.md`
(v1, not edited) aligned to design v6.7/v6.8 on the b164 conflict C4** (`agents-1210b/b164-v6.7-h1-readiness.md` §4);
changes listed in `q9-q11-v2-changes.md`. This file decides Q10 for design v6.8: its sha256 is the lock-block field
"q10-rule hash" (design v6.8 §23a), so it is fixed at H1, and a change after H1 is a new design. Cases:
`q10-cases-v2.md`.

## 1. Scope

Q10 is per initiated song, 0 or 1, with the same rule text for both arms and both Q11 variants (design v6.8 §6: under
variant B Q is Q1..Q10, and Q10 is this rule unchanged). It is decided by NE5', an independent checker that never links
product code, from raw records; the product's lineage sidecar is evidence to check, never authority. Every Q10 failure
also gets a cause class (§6). The class is a scoring and reporting label: the primary analysis always keeps Q = 0 for a
failed song, and the class enters only the pilot no-go of design v6.8 §12 G2(b) and the §18 instrument-excluded
sensitivity, as §8 states.

## 2. Origins and status

| Origin / status | Definition | Qualifies |
|---|---|---|
| `model_direct` | The note is in an accepted model answer of this attempt (accepted = the last answer of a window attempt that passed ingest and was merged) | yes |
| `model_selected_tool` | The note is in a tool result delivered in this attempt before the accepted answer, and the accepted answer re-emits it (copy-through) or names that result by id so the pipeline expands it | yes |
| `deterministic_expansion` | Produced from a qualifying root by a whitelisted transform that NE5' reproduces itself (MGL repeat, loop or pattern expansion, merge, declared tick conversion, declared clamp at the song end) | yes, only with a qualifying root |
| `native_autonomous` | Engine output without model selection: skeleton note, offline window, native fill, critique rewrite, unselected suggestion, announced fallback (with its reason) | no |
| `silent_fallback` | Offline material after a provider or role failure with no announcement; also a product defect | no |
| status `unattributed` | NE5' cannot establish an origin: no match, rejected or superseded draft, multiplicity exhausted, undeclared transform, missing or mismatched record. A status, never a sixth origin | no (fail-closed) |

A P+ song can reach only `model_direct` and `deterministic_expansion` (P+ has no tools). A note that matches both an
unselected native result and the accepted answer takes its causal source from the accepted answer. A mock answer never
qualifies in a real-labelled run. Mapping from b85r6 §5.2: `autonomous_native` = `native_autonomous`; `fallback` =
`native_autonomous` if announced, `silent_fallback` if not.

## 3. Q10 rule

Q10 = 1 iff all hold: (a) every raw record of §4 is present, parseable, not duplicated and consistent with the wire
record; (b) the NE5' rebuilt multiset equals the final SMF multiset, with multiplicity; (c) every exported note has a
qualifying origin; (d) the sidecar agrees with the rebuild (§5). Otherwise Q10 = 0. An initiated song with a missing
export, result file or required log has Q10 = 0.

## 4. Raw records and the NE5' rebuild

Raw records: accepted answer bytes of every window with their response sha256; delivered tool-result receipts (tool
name, arguments hash, handler digest, result sha256, delivery time relative to the accepted answer); the declared
initial snapshot; the wire `result` record of every request (id, success, response sha256, stop reason, usage); run
labels (real or mock) and binary identity.

Rebuild: (1) parse each accepted answer with NE5''s own reader and expand declared whitelisted transforms; take
delivered tool results only when the answer selects them; reject tool results from the future (after the accepted
answer), from another arm, another song, a rejected draft or a stale revision, or not delivered. (2) Apply the declared
export rules (tick rounding, clamp at the song end E, role to track and channel). (3) Compare with the parsed final SMF
as a multiset of canonical events (role, channel, track, on tick, off tick, pitch, velocity) with multiplicity; private
note ids need not survive export. A superseded note with an explicit supersession record that is never exported is not
a failure.

## 5. Sidecar check

The sidecar (keyed by stable note id; fields of b98 §2.2) must, for every exported note, name a cause equal to the
rebuild's: same accepted answer or delivered tool result, same transform chain, same multiplicity index, a current (not
superseded) record, the run's binary identity and run label. A sidecar that matches by tuple but names a wrong cause
fails. A transform chain with a cycle or a missing parent fails.

## 6. Cause classes (decided in this order)

Design v6.8 §7 has two cause classes, model-caused and instrument-caused, with instrument = "NE5' rebuilds from raw
logs but the sidecar or a wire field disagrees or is missing". This section applies that definition; `ambiguous` is a
reporting label for the one residue the definition does not reach.

1. **Record check.** If any raw record of §4 is missing, truncated, duplicated, unparseable or inconsistent with the
   wire record, or a run label or binary identity is false:
   - **instrument-caused** iff (i) the wire `result` record of the affected request is missing (a missing wire field,
     design v6.8 §7), or (ii) the wire `result` record proves an intact accepted answer for the affected window
     (successful result with a response sha256), so the defect is in the product's records, or (iii) the defect is a
     false run label or binary identity (for example a mock answer in a real-labelled run);
   - otherwise **ambiguous**: the wire `result` record is present and itself shows no intact accepted answer
     (unsuccessful), so NE5' cannot rebuild the window and no wire field is missing.
2. **Rebuild.** With records intact, if the rebuilt multiset differs from the SMF or an exported note has no qualifying
   origin: **model-caused**. This is design v6.8 §7's non-instrument class: the failure is visible on raw records and
   no sidecar or wire field is involved. It includes route material (`native_autonomous`, `silent_fallback`) and
   exporter defects (a note dropped, duplicated or changed at export: the scored SMF differs from the rebuild), which
   are also flagged as product defects. The flag is a report, not a class.
3. **Sidecar.** With records intact and rebuild equal to the SMF with every origin qualifying, if the sidecar fails §5:
   **instrument-caused**.
4. Otherwise Q10 = 1 (cause none).

## 7. Precedence

A song with more than one failure takes one class: model-caused if any model-caused failure exists, else
instrument-caused if any, else ambiguous. Every other failure of the song is recorded beside it as a flag (for example
an **instrument flag** on a model-caused song). Flags are reported per arm; they are not a class and add no no-go.

## 8. Pilot no-go and sensitivity

- **Pilot:** design v6.8 §12 G2(b), the H1 cell "any instrument failure", applies as written: a pilot song whose Q10
  class is instrument-caused is no-go for this design (no exclusion, no retry, no second pilot). This file adds no
  other no-go: an ambiguous song, an instrument flag on a model-caused song and a product-defect flag are scored
  (Q = 0) and reported only.
- **Main:** the primary keeps Q = 0 for every Q10 failure. The per-arm table reports initiated cells and the counts of
  model-caused, instrument-caused and ambiguous songs and of flags. The §18 instrument-excluded estimate (a named
  sensitivity, never the primary) excludes songs whose only failing checks are Q10 or Q11 failures classed
  instrument-caused or ambiguous: ambiguous counts as instrument for this sensitivity only. Model-caused songs, exporter
  defects included, stay as failures.

## 9. Design listing

Design v6.8 §7 lists the five origins: "Five origins (`model_direct`, `model_selected_tool`, `deterministic_expansion`,
`native_autonomous`, `silent_fallback`) plus checker status **unattributed**; only the first three qualify." Design
v6.8 §6 names this file, and its sha256 is the lock-block field "q10-rule hash" (§23a), filled at H1.

## 10. Departures and limits

1. Adds the reporting label **ambiguous** to b108's two classes, for a record defect whose wire record is present and
   shows no intact answer. It is not an instrument failure under design v6.8 §7, so it adds no no-go; it counts as
   instrument only in the §18 instrument-excluded sensitivity. A missing wire `result` record is instrument-caused
   (design v6.8 §7: a wire field missing), not ambiguous (v1 classed it ambiguous).
2. "Model-caused" covers route and exporter defects (b108 named only the model's own material), because design v6.8
   §7's instrument class is limited to sidecar and wire fields; the product-defect flag keeps them visible.
3. Limits: NE5' still reads product-written records (answer bytes, receipts); a record writer that is consistently
   wrong in the same way as the wire record would not be caught. Tool replay on the pinned handler is a separate
   reproducibility check (b98 §2.3 step 6), not part of Q10.
