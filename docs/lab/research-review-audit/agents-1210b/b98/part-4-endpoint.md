# b98 part 4: endpoint rules Q9, Q10, Q11 and Q1-Q8 edges (13.R8 items 4-7)

Doc-only, outcome-blind, 2026-12-10. Candidate rules for F0a-2/F0b-2; frozen only by hash before the pilot, after
synthetic calibration, never from pilot or main data. Starting points: b85r6 part 5 (V text), R7 §3 (r7.md:44-68).
Labels V/R/I/U as in the main file; everything below is **I** unless marked.

---

## 1. Q9: scoped reference overlap and injection (item 4)

**Name:** "no scoped reference overlap or injection under the registered rule". Q9 = 1 iff 9a, 9b, 9c hold; 9d is a
pre-freeze screen. Report 9a/9b (injection, process) and 9c (overlap alarm) separately. Never claim originality,
copyright clearance or absence of copied material in general (R7 §3).

### 1.1 Reference identity

- R = a frozen list of permitted synthetic references: (path, sha256 of file, track index, role) for the MG-060 reference
  as produced by the pinned build and every dev fixture the study route or its tests use, plus the planted positives.
  Same list for both arms. Nothing sealed, restricted or external is read. List hash in the protocol.
- A reference id in a tool result or log resolves only through this list; an id not on the list, an alias of a listed id
  (same content, different id) or a truncated id is resolved by content hash, not by name (planted case 10).

### 1.2 Event representation (per non-drum track of the song and of each R track)

1. Read note-on/off pairs per (track, channel, pitch); velocity-0 note-on = note-off.
2. **Quantise onsets** to the sixteenth grid with exact integer arithmetic for any PPQ: q(t) = floor((8 t + PPQ) /
   (2 PPQ)) for 4/4 (i.e. round(4t / PPQ), exact halves round up). No floating point.
3. **Event = onset group:** all notes of the track with the same q form one event; its pitch set is the **sorted set of
   distinct MIDI pitches** (chord-note order in the file is irrelevant; duplicate pitches at one onset collapse).
4. Event attributes: P = pitch set (absolute); top = max(P); IOI = q(next event) - q(this event) in grid steps (the
   last event has no IOI). Velocity, duration, channel, track name and program are ignored.
5. Two views share the event list: **exact view** compares P; **near view** compares (top-interval from the previous
   event's top, sorted intervals of P below its top), which is transposition-invariant.

### 1.3 Matches and alignment

- A run of length k at song events i..i+k-1 matches R track r at events j..j+k-1 (any j, any r): **exact** if P and IOI
  are equal for all k events (IOI compared for the first k-1); **near** if, in the near view, the mismatching events
  satisfy the mismatch rule below. No time scaling, no retrograde, no inversion (known limits, reported).
- **Mismatch denominator (sliding, alignment-free):** an event mismatches if its near-view value or its incoming IOI
  differs. A near run of length k >= 24 is valid iff **every window of 12 consecutive events inside the run holds at most
  one mismatch**. So two mismatches inside any 12 consecutive events break the run (R7's clustered case fails as a match),
  and the rule never depends on where 12-event blocks are anchored.
- Runs are maximal (extended while the rule holds).

### 1.4 Triviality filter (applied to each matched run, before thresholds)

A run counts only if all hold: at least 4 distinct pitch classes; at least 3 distinct top-intervals; not monotone
stepwise (all |top-interval| <= 2 with one sign); not a single repeated pitch; not periodic with a period whose span is
<= 16 grid steps (one 4/4 bar) over the whole run; pitch-class union not contained in one triad. Filtered runs are
reported per arm, never failed.

### 1.5 Fail rule per track (filter order: quantise -> events -> maximal runs -> filter -> thresholds)

- Exact filtered run of length >= k_e = 16, or near filtered run >= k_n = 24, or
- **coverage:** the union (no double counting) of song-track event indices inside filtered runs of length >= 8 (exact or
  near) covers >= 50% of the track's events. Coverage is computed on the union of covered indices / track event count,
  with the 49% vs 50% boundary as a planted case.
- **Short tracks:** a track with < 8 events cannot fail 9c (reported); 8-15 events can fail only by coverage.
- Drums: excluded from the fail rule; exact drum overlap of 4 or more bars reported descriptively. Chord-symbol or
  root-progression equality never fails. Any failing track fails the song.

### 1.6 9a and 9b (process guard, kept in every variant)

- 9a: the oracle rebuilds the initial state from the brief alone; zero notes; tempo, meter, bars, sections, roles equal
  the brief; envelope hash equals the route's recorded initial hash. **Hidden native chord/motif snapshot** fails even
  with an empty note list (planted case 9).
- 9b: no request, tool description, tool result, inlined block or snapshot contains listed reference note material:
  exact sha256 of each listed note block, a rolling hash over 16-note windows **and over any listed block regardless of
  triviality** (so a trivial-only injected block still fails 9b, planted case 1). The F4 one-note system example is
  listed and exempt.

### 1.7 9d arm-neutral tool screen (before freeze, 0 USD)

Every offered note-producing tool is run at its defaults, its parameter boundary cases (min, max, each enum value) and
a declared, seeded reproducible grid sample; outputs go through 9c against R. Collisions without injection: change the
synthetic reference construction or restrict the tool before freeze, documenting the loss of treatment scope. Never
suppress a genuine injected reference because GEN reproduces it easily; never re-parameterise after the pilot; never drop
GEN-only failures. The calibration reviewer does not see arm outcomes.

### 1.8 Calibration and planted cases

Calibration (disjoint sets): common-pattern negatives must pass (b85r6 5.1 list); at least 100 independent synthetic
songs from briefs and seeds disjoint from R must give 0 false fails (0 of 100 bounds the rate below about 3% one-sided
95%, not zero; R7); planted positives must fail; final validation on a separate fixture set; thresholds, definitions and
both-arm fixture verdicts frozen by hash. b85r6's 13 positives/negatives stay; **R7's 10 new planted cases**:

| # | Plant | Expected |
|---|---|---|
| 1 | Injected reference block of trivial notes only | 9b fails (9c may pass) |
| 2 | One nontrivial copied segment split across two windows / two tracks | 9c fails if the per-track run or coverage reaches threshold; report split |
| 3 | Copied chord with simultaneous notes reordered in the file | 9c fails (pitch set sorted) |
| 4 | Same rhythm at PPQ 96 and PPQ 960 | identical events; same verdict |
| 5 | Onsets at a sixteenth boundary +-1 tick | exact halves round up; verdict per q(t) table |
| 6 | Overlapping matched runs covering 49% vs 50% | pass vs fail (union, no double count) |
| 7 | 24 events with two mismatches inside one 12-event span | not a near match (pass unless other rules fire) |
| 8 | Reference-like valid native output not injected (generator reproduces a span) | 9d screen catches before freeze; after freeze 9c counts it in both arms |
| 9 | Empty note list with hidden native chord/motif snapshot | 9a fails |
| 10 | Fake short or aliased reference id in a tool result | resolved by content hash; injected content fails 9b |

Known limits (stated): fragmented, retimed, augmented, inverted or retrograde material; material below k thresholds.

### 1.9 Fallback 9c (if the detector cannot be qualified)

If calibration cannot separate the detector's own synthetic collisions from leakage without removing known positives,
then by prospective owner/reviewer decision before registration (never after arm data): **9c becomes descriptive**
(reported per arm, never in Q), **9a and 9b stay in Q** as the hard injection/process guard, and the results say "no
injection of listed reference material" only.

---

## 2. Q10: note lineage (item 5)

### 2.1 Origins and status

| Origin / status | Definition | Qualifies |
|---|---|---|
| `model_direct` | Note in an accepted model answer of this attempt | yes |
| `model_selected_tool` | Note from a tool result delivered in this attempt **before** the accepted answer, and the accepted output incorporates it (copy-through or explicit typed reference) | yes |
| `deterministic_expansion` | Produced from a qualifying root by a whitelisted transform the oracle reproduces independently | yes, only with an eligible root |
| `native_autonomous` | Engine output without model selection: skeleton, offline window, native fill, critique rewrite, unselected suggestion, **announced fallback** (with its reason) | no |
| `silent_fallback` | Offline material after a provider/role failure with no announcement; also records a product defect | no |
| status **unattributed** | Checker cannot establish an origin (no match, rejected draft, count exhausted, undeclared transform, missing or mismatched log). Invalid/unknown status, never one of the five | no (fail-closed) |

Same rule text for both arms; P+ can only reach `model_direct` and `deterministic_expansion`.

### 2.2 Sidecar fields (product writes; evidence to check, not authority)

Keyed by stable note id: run id, cell id, arm, window, attempt, accepted answer id and response sha256, request id,
tool-result id and sha256 (if any) with tool name, arguments hash, handler digest, delivery time relative to the
accepted answer; source event identity and multiplicity index; parent note id(s) and ordered transform chain (transform
name, parameters, declared tick conversion); supersession record (superseded_by, reason); final export mapping (track,
channel, canonical event index). Stored beside the score; **no new Note fields** and no change to old golden bytes.

### 2.3 NE5' reconstruction (independent)

1. From accepted response bytes, delivered tool-result receipts, the declared initial snapshot and the transform
   whitelist, rebuild the expected note multiset per role with its own parser (MGL subset reproduced independently; an
   unsupported transform is a no-go before freeze, hand goldens alone are not enough).
2. Apply the declared export rules (tick rounding, clamp at E, role -> track/channel).
3. Compare with the parsed final SMF as a **multiset with multiplicity** over canonical events (role, channel, track, on
   tick, off tick, pitch, velocity); private note ids need not survive export.
4. Check the sidecar against the reconstruction; a sidecar that matches by tuple but names a wrong cause fails.
5. Reject tool results from the future, another arm, another song, a rejected draft, a stale revision or an unavailable
   result. Missing lineage, unverified transformation or mismatched logs on a started song: Q10 = 0.
6. Tool replay on the pinned handler is a separate reproducibility check, not musical correctness.

### 2.4 R7's 7 added fixtures (beside b85r6's 13)

| # | Fixture | Expected |
|---|---|---|
| 1 | Two identical notes from distinct accepted source events; export drops or duplicates one | multiset and id mapping detect it; Q10 = 0 |
| 2 | Same note from an unselected native result and from a genuine accepted answer; plus a fake sidecar citing the native result | causal source = accepted answer qualifies; fake sidecar fails |
| 3 | Stale, sibling or cross-arm tool-result id; tool result timed after the accepted answer; response hash reused for another window | unattributed; Q10 = 0 |
| 4 | Valid nested repeat/merge with declared tick conversion; an extra non-whitelisted transform; a cycle; a missing parent; source multiplicity exhausted | first qualifies; the others Q10 = 0 |
| 5 | Announced offline fallback; a model answer that selects a native suggestion | first `native_autonomous` (fails); second `model_selected_tool` (qualifies), both arm rules |
| 6 | Crash/resume between answer receipt, merge, sidecar write and export; missing, truncated or duplicate record; wrong binary identity; partial export; mock answer in a real-labelled run | all fail closed |
| 7 | Deleted/superseded note with explicit supersession never exported; an exported note without current lineage | first no false failure; second Q10 = 0 |

---

## 3. Q11 verdict (item 6): **A, uniform Q1-Q11**, with B fixed prospectively as the only alternative

**Q11 (route-appropriate):** every required window's accepted answer is linked to a successful, non-truncated wire
`result` (normalised stop reason not in max_tokens/length/context-exceeded/refusal); no offline musical fill; no
contradiction with any role outcome the route writes. A truncation recovered by a later valid accepted answer does not
fail (reported). Commentary-only omission outside the required musical output is descriptive. Missing required schema on
the candidate build blocks F0; missing required per-song evidence after start fails Q11.

Reasons for A (I):

1. **One endpoint for every cell** (R7 §3; b89 C-04): b87's "schema gap -> not estimable -> Q1..Q10" would give some songs
   ten checks and others eleven, and could be triggered differently per arm.
2. **It is the only check on the wire record itself.** Q10 traces notes to accepted answers in the answer log; Q11 ties
   each accepted answer to an independent wire `result` record (stop reason, usage). That is the §70 defect class
   (truncation followed by silent offline material; rulings §70, R) checked at the layer that recorded it.
3. **Low cost to precision.** On the study route (critique 0, no native fill, symmetric repairs) Q11 should fail almost
   only where Q1 or Q10 also fails, so it adds little floor risk; a song failing only Q11 is a defect worth counting.
4. b85r6 5.2's "keep Q11 descriptive" was about b81's Coordinator-role form (F7: the window route writes no
   `generation.role_outcomes`); R7's route-appropriate form removes that objection. b81 §2.5 stays the product-side
   acceptance for MG-1141 (Coordinator routes), unchanged.

**B** (Q = Q1..Q10, Q11 descriptive) only if the wire-result schema cannot be qualified at F0 exit, chosen by the owner for
every cell before registration; then Q1 and Q10 must still reject untraceable or truncated accepted material.

---

## 4. Q1-Q8 edge rules (item 7)

Base: b85r6 5.3 (V text) with R7 §3 additions (marked R7). Each row gets a positive and a negative planted fixture with
hand-computed values and a second implementation for Q3-Q8.

| Check | Topic | Rule |
|---|---|---|
| Q1 | Run integrity | Unresolved uncertain request, ceiling stop, halt, missing end record: Q1 = 0. A registered zero-token retry is scored; attempt 1 is reported. Q1 rests on driver receipts and hashes: independence limited (R7). |
| Q2 | Export identity | Exactly one export; sha256 equals the recorded hash; zero bytes or second export: Q2 = 0. |
| Q3 | Format | Format 1 only (format 0 fails); any PPQ including not divisible by 4 (R7); SMPTE division fails; malformed events fail. |
| Q3 | Lifecycle | Velocity-0 note-on = off; every note-on closed on the same channel and pitch before its track's EOT; unmatched on fails; orphan off reported, passes (fixed policy). Exactly one EOT per track, at or after the last event; no musical event after EOT. Drums still lifecycle-checked. |
| Q3 | Same-tick ordering | At one tick on one channel/pitch, off before on (abutting notes) is valid; on before off at the same tick for the same pitch is read as the abutting pair, never a zero-length note (R7). |
| Q4 | Tempo | Tick 0 tempo = round(60,000,000 / BPM) +-1 microsecond; identical duplicate tick-0 tempo per track passes, reported; any conflicting or later tempo fails (R7 planted). |
| Q4 | Meter | 4/4 at tick 0; any other time signature event fails; key signature and markers ignored. |
| Q5 | Span | E = 32 bars x 4 x PPQ. Note-on at or after E, or note-off after E, fails. Optional rests and tail inside E allowed (R7). Declared F16 form rule (if kept): every 8-bar span has an onset. |
| Q6 | Roles and tracks | Role map from the sealed manifest (role -> track index, channel), not names. Drums on channel 10 only; other roles one distinct non-percussion channel each; a role over two tracks/channels fails; conductor track holds only tempo/meter (anything else fails, R7). Extra empty tracks pass, reported; extra non-empty track fails; required role empty fails. |
| Q7 | Sections | Boundaries from the brief; a required role with zero onsets in a required section fails; marker text reported only. |
| Q8 | Notes | Same-pitch overlap on one track/channel fails; two same-pitch notes with the same onset fail; zero-length notes fail; velocity 1-127; pitches in the role range table; drums in the frozen GM table; overlap and dangling notes reported separately (R7). Drums exempt from overlap. |
| all | Other events | CC, program change, pitch bend allowed and ignored. **SysEx excluded from F16: any SysEx fails Q3** (R7 preference, prospective); parser is inert (no shell/file/network from MIDI); malicious or unexpected meta events fail Q3. |
| all | Missing | Started song with no export, result file or required log: Q = 0. Unstarted cell: administrative missing. |
