# B85 R6 parts 5, 6 and 9: X7 endpoint lineage, X1 tool treatment (scientific side), X2/X3 replay and repair

Doc-only research input for 13.R6. Outcome-blind: no run outcome, Q value, per-arm value or result field was read or
inferred. Code read only at `3190b5597` with `git show` / `git grep`. Labels: **V** = verified in text or code at the
pin; **R** = reported by the lead or by an earlier note, not re-checked here; **I** = inference or proposal;
**U** = unknown. Nothing here allocates an id, authorises spend, registers a protocol or changes a rule.

Sources: 13.R5 (§4 Q1-Q10, X2, X3; §5 X1; §9 X7), b75 v3 §2-§5, b82 (M1, M4, M5, M7, M8), b81 §1.2 and §2.5 (Q11),
b70 part 4 §5-§6.

**Label warning (V).** 13.R5 §5 and the brief for this note call the curated generation-assistance set "option A" and
the six read-and-check tools "option B". b75 §2.5 uses the opposite letters (its option A is the read-and-check set).
This note uses names, not letters: **GEN** = curated per-role generation-assistance set; **RDR** = six read-and-check
tools (`score_summary`, `score_sections`, `score_notes`, `score_harmony`, `score_motifs`, `window_check_draft` with
the metric part off). v4 of the design should keep names and drop letters.

---

## Part 5. X7 endpoint: Q9, Q10 and edge rules for Q1-Q8

### 5.0 Code facts that the endpoint must work around (V, at 3190b5597)

| # | Fact | Where |
|---|---|---|
| F1 | The shipped fullsong route builds its structure from the MG-060 reference: `cmdFullSong` takes `orch::offlineReference()`; `runFullSongWorkflow` uses `options.request` if set, else `offlineReference()` (`gen::composeSong(referenceStudyRequest())`). | `real_validation.cpp` cmdFullSong ~1992; `full_song_workflow.cpp:43, 316` |
| F2 | The skeleton is the reference with every track's notes cleared (tracks, sections, tempo and meter kept). So the initial state is already note-empty, but its structure comes from the reference, not from a brief. | `full_song_workflow.cpp:45-49` |
| F3 | A window not selected for the provider (`providerWindows` filter, or the offline variant) is written by `windowPatch(reference, w)`: the reference's own notes, labelled `providerProfile "offline"`, `model "native"`. This is native fill with reference material. | `full_song_workflow.cpp:366-373` |
| F4 | The system text carries one example note per window (pitch 62, or 36 on drums, at the window start, a quarter long, velocity 96). | `WindowContextProvider::systemFor`, `real_validation.cpp` ~1632-1655 |
| F5 | The wire log `dispatch` event records sizes, `input_upper_estimate`, `max_tokens`, `worst_usd`, `tools_offered`, but no request body; the `result` event records usage, stop reason and tool names, but no answer text. Answer bodies exist only in the checkpoint file (`answer` events with the full response and `request_hash`), and only when a checkpoint is enabled. | `real_validation.cpp:455-470, 494-527, 781-787` |
| F6 | `cmdFullSong` defaults `--critique` to 1. A critique round can keep a revised draft. | `real_validation.cpp` ~2032; `full_song_workflow.cpp:446-471` |
| F7 | The window route does not run Coordinator roles; provenance at the job level is the job's `providerProfile` and `model` fields. b81's Q11 reads Coordinator role outcomes (`generation.role_outcomes`), which this route does not produce. | `full_song_workflow.cpp:356-410`; b81 §2.5; b82 M8 |

Consequences (I): the study route needs a brief-only initial-state builder (b75 §2.6 item 1), no provider-window
subset, critique 0, and a raw answer log plus tool-result log on every request (not only when a checkpoint is on).
Without F5's gap closed, neither Q9's "no injected reference" nor Q10 can be checked independently.

### 5.1 Q9: bounded leakage guard (not originality)

**Name and claim (I).** Rename Q9 to "**no reference leakage (scoped)**". It checks that no material from a fixed,
listed set of permitted synthetic references reached the exported song, by the two routes the study can create:
injection (the reference reached the model or the score) and reproduction above a fixed overlap threshold. It makes
no originality, plagiarism or copyright claim and searches no external, restricted or sealed data. An original song
must never fail for sharing a common progression, scale, arpeggio or groove.

Q9 = 1 only if all of 9a-9d hold.

**9a. Empty initial state (process check).** The oracle rebuilds the initial state from the brief's structured
fields alone with its own builder and compares: zero notes on every track; tempo, meter, bar count, sections and role
list equal to the brief; the envelope hash equal to the route's recorded initial hash. A planted initial state with
one leftover note, and one built from the MG-060 reference structure (F2) when the brief differs, must fail.

**9b. No injected reference (process check).** Over the raw request log (every system text, user turn, tool
description, tool result and inlined song-facts block of every request in both arms) and every snapshot the route
wrote: no span of reference note material. The test is the same overlap rule as 9c applied to note lists found in
request text (JSON note arrays, MGL), plus an exact check that no request contains the serialised MG-060 reference or
any listed fixture file in whole or in part (sha256 of each listed fixture's note block, and a rolling hash over
16-note windows). The F4 example note is listed and exempt (one note; below every k). A planted run with the MG-060
reference loaded into the inlined song facts or into a tool's base snapshot must fail (b75 §2.6 item 2).

**9c. Overlap with the permitted reference set (outcome check).**

- *Reference set R (frozen list, hashed):* the MG-060 reference composition as produced by the pinned build; every
  repository MIDI/MGL dev fixture used by the study route or its tests (enumerated by path and sha256 at freeze); the
  planted positive fixtures below. Nothing else. No sealed, restricted or external corpus is read.
- *Event representation (per track):* notes sorted by (onset, pitch). Non-drum monophonic view = the highest pitch per
  onset; polyphonic view = (onset, sorted pitch set). Onsets quantised to the sixteenth-note grid of the file's PPQ
  (PPQ/4 ticks). Inter-onset interval (IOI) in grid steps. Velocity, duration, channel and track name are ignored
  (so changing them cannot evade the test).
- *Exact overlap:* a run of at least **k_e = 16** consecutive events whose absolute pitches and IOIs equal a run in
  some track of R (any time offset, any track of R).
- *Near overlap:* a run of at least **k_n = 24** consecutive events whose pitch-interval sequence (transposition
  invariant) and IOI sequence match a run in R with at most one mismatched event per 12.
- *Non-triviality filter:* a matched run counts only if it has at least 4 distinct pitch classes and at least 3
  distinct pitch intervals, and is not a monotone stepwise scale run, a single repeated pitch, a repeated one-bar cell
  (period of 1 bar or less) or a plain arpeggio of one triad. Matches removed by the filter are reported, never failed.
- *Fail condition per track:* any exact run of length k_e after the filter, or any near run of length k_n, or matched
  runs (exact or near, k >= 8 after the filter) covering at least 50% of the track's events.
- *Drums:* excluded from the fail rule (GM grooves are highly conventional); exact drum-pattern overlap of four or more
  consecutive bars is reported descriptively per arm.
- *Harmony:* chord-symbol or root-progression equality is never a failure. A harmony track fails only through the
  polyphonic view (same voicings and rhythm), with k_e counted in note events, not chords.
- *Denominator:* Q9 is per song (any failing track fails the song). Per arm the report gives songs with any
  above-filter match of length >= 8 (descriptive), songs failing 9c, and the matched-run length distribution.

**9d. Arm-neutral tool screen (pre-pilot, 0 USD) (I).** The MG-060 reference is itself output of the native
generator (F1). A generation-assistance tool called with default or reference-like parameters can regenerate reference
spans without any leak, which would make Q9 an arm-differential trap for T. Before freeze, every offered tool that
returns notes is run over its parameter grid (or a seeded sample of it, plus its defaults) and its outputs are run
through 9c against R. Any tool that reproduces a failing run is re-parameterised, given a disjoint seed range, or
removed before freeze. After freeze, a 9c failure in T counts as a failure exactly as in P+.

**Thresholds and false-positive control (I).** k_e, k_n, the mismatch rate, the 50% coverage share and the filter
are proposals. They are frozen before the pilot by a person who has not seen the tool list (b75 §5.3), after a 0 USD
calibration:

| Fixture set | Expected |
|---|---|
| Common-pattern negatives (must pass): major and minor scale runs, Alberti bass, I-V-vi-IV and i-VI-III-VII block chords, four-on-the-floor, root-octave eighth bass, up/down triad arpeggios, a repeated single note, the F4 example note, a 2-bar riff repeated through a track | pass, 0 failures |
| Independent synthetic songs: at least 100 offline-engine songs from briefs and seeds disjoint from R, plus hand-written original fixtures | false-fail 0 of the set (if any fail, raise k before freeze, never after the pilot) |
| Planted positives (must fail): a whole reference track copied; 4 bars of a reference track inside an otherwise original track; the same transposed +5; shifted by one bar; with velocities and durations changed; moved to another track and channel; split across two windows | fail |
| Planted near-misses (documented): one note in 8 altered; retrograde; rhythm augmented x2 | pass; listed as known limits |

Wording rule: results say "no listed reference material above the stated threshold", never "original" or "no copied
material".

### 5.2 Q10: note provenance classes

**Classes (I).** Every exported note gets exactly one class. The oracle assigns it from logs, not from the product's
own provenance fields.

| Class | Definition | Qualifies? |
|---|---|---|
| `model_direct` | The note (track, onset tick, pitch, duration, velocity, after the frozen export transforms) appears in an **accepted** model answer of this run. Accepted = the last answer of a window attempt that passed ingest and was merged. | yes |
| `model_selected_tool` | The note appears in a typed tool output returned to the model in this run (recorded tool-result log with handler digest and arguments), and the model's accepted answer either re-emits it (copy-through) or references that output by id and the pipeline expands it. Copy-through notes that match both the answer and a tool output take this class. | yes |
| `deterministic_expansion` | The note is produced from qualifying material by a transform on a frozen whitelist that the oracle reproduces with its own code: MGL compile expansions (repeat, loop, pattern), merge, tick conversion at export, declared clamps. | yes, if the source note qualifies |
| `autonomous_native` | Produced by an engine without a model selection in this run: offline window (F3), skeleton notes, native fill, critique rewrite (F6), any engine output the model did not accept. | **no** |
| `fallback` | Produced after a provider failure by offline material (announced or not). The silent subset is also flagged as a product defect (b81 §1.2). | **no** |
| `unattributed` | No match in any log, a note from a rejected or superseded draft, a duplicated note beyond its source count, a note changed by an undeclared transform. | **no** (fail-closed) |

**Qualification rule, equal across arms (I).** Q10 = 1 iff every exported note is `model_direct`,
`model_selected_tool` or `deterministic_expansion` traced to an accepted answer of this run. The rule text is
identical for P+ and T. P+ has no tool log, so its notes can only be `model_direct` or `deterministic_expansion`; T is
not penalised for using its treatment, and P+ gets no native fill. Matching is a multiset match (counts matter).
Notes of mock-provider answers qualify only in fixtures labelled mock; a real run with any mock-labelled answer fails.

**Independent verification (I; answers b82 M7).** The oracle reads (1) a raw answer log with every response body
linked to its request hash, (2) a tool-result log with tool name, arguments, handler digest and output, and (3) the
exported `.mid`. It parses role-result JSON and MGL with its own reader (or, for MGL expansions it cannot reproduce,
hand-computed goldens on planted answers) and never calls the product compiler to build the mapping. Tool outputs are
taken from the log; a separate 0 USD replay check re-runs the pinned handler on the logged arguments and reports any
mismatch (handler non-determinism) as a defect. The residual dependence on the product's log writer is stated as a
limit, with planted truncated-log and duplicated-line fixtures (b82 M7).

**Planted cases (0 USD, mock or fault-injection provider):**

| Plant | Expected class | Q10 |
|---|---|---|
| Control: every window answered, accepted, merged | `model_direct` 100% | 1 |
| One offline window (`providerWindows` subset, F3) | `autonomous_native` | 0 |
| A note from a draft rejected at ingest, leaking into the merge | `unattributed` | 0 |
| An accepted note transposed by +1 at export | `unattributed` | 0 |
| A tool output the model did not include, inserted by the pipeline | `autonomous_native` | 0 |
| A tool output re-emitted by the model in its answer | `model_selected_tool` | 1 |
| A tool output referenced by id and expanded | `model_selected_tool` | 1 |
| An MGL repeat expanded to 4 bars | `deterministic_expansion` | 1 |
| A merge that duplicates one note | `unattributed` (count exceeds source) | 0 |
| A truncated role answer followed by offline material (b81 path B) | `fallback` | 0 |
| A critique round that keeps a revision (F6, critique 1) | `autonomous_native` | 0 |
| Skeleton with one note left | `autonomous_native` | 0 |
| Answer log missing one answer | `unattributed` | 0 |

Per arm the report gives the share of notes in each class (descriptive), never used to rescore Q.

**Q11 (b81) on this route (I, agreeing with b82 M8).** Q10 subsumes every note-affecting fallback. b81's Q11 is
defined on Coordinator role outcomes that this window route does not produce (F7), so adding it as written would fail
closed on a missing field. Keep Q11 descriptive for the study route; count `commentary_omitted` and truncations per arm
as mechanism measures; define a started run whose result file or logs are missing as Q = 0 (oracle fail-closed),
distinct from unstarted rows (missing).

### 5.3 Edge rules for Q1-Q8 (I)

| Topic | Rule |
|---|---|
| Song span | End tick E = 32 bars x 4 beats x PPQ. Span comes from note events only. |
| Trailing silence | Allowed inside the 32 bars. Added rule (Q5b): every 8-bar span of the form contains at least one onset from some role, so a song cannot end in 8 or more silent bars or have an 8-bar hole. Beyond that, silence never fails. |
| Notes past the end | Any note-on at or after E, or any note-off after E, fails Q5. A writer clamp that cuts a note at E must be on the transform whitelist (and then the note qualifies under Q10 only if the clamp is declared). |
| End-of-track | Exactly one per track, at a tick >= the track's last event; meta events at E are allowed. Missing or duplicate EOT fails Q3. |
| Rests | Optional rests never fail. A role required in a section by the frozen requirement table with zero onsets there fails Q7. |
| Empty material | A song with zero notes fails Q6 (and Q5/Q7). A required role with an empty track fails Q6. Extra empty tracks pass and are reported; an extra non-empty track not in the manifest fails Q6. |
| Track and channel identity | Role mapping comes from the route's frozen role manifest (role -> track index and channel), not from track names. Format 1 is required (format 0 fails Q3); a conductor track holding only tempo/meter is excluded from role counting. Drums on channel 10 (index 9) only; each other role on one non-percussion channel, distinct between roles. A role's notes spread over two tracks or channels fail Q6. Track-name mismatches are reported, not failed. |
| Tempo rounding | Expected value = round(60,000,000 / BPM) microseconds per quarter (128 BPM -> 468750); accept that value or +-1 microsecond. Identical duplicate tempo events at tick 0 (one per track) pass and are reported; any other value or any later tempo event fails Q4. |
| Meter | 4/4 (nn 4, dd 2) at tick 0; clocks and 32nd fields ignored; any other time signature event fails Q4. Key signature and marker metas are ignored. |
| PPQ | Any PPQ; bars computed from it. SMPTE time division fails Q3. |
| Same-pitch overlap | On one track and channel, a note-on of pitch p while p is sounding fails Q8; two notes of p with the same onset fail Q8. Abutting (off tick = next on tick) passes. Different-pitch overlaps (chords, legato) pass. Drums are exempt from the overlap rule (drum durations are not meaningful) but not from the lifecycle check. |
| Stuck notes (lifecycle, separate from overlap) | Note-on with velocity 0 is a note-off. Every note-on must be closed on the same channel and pitch before the track's EOT; an unmatched note-on fails Q3. An orphan note-off is reported and passes. |
| Duration and velocity | Zero-length notes (on and off at one tick) fail Q8; velocity 1-127. Pitches inside the role's range table; drums inside the frozen GM percussion table. |
| Missing sections | Section boundaries come from the brief's form, never from file markers. Missing or wrong marker text is reported only. Q7 checks onsets against the brief's sections. |
| Invalid export | Zero bytes, unparseable, more than one export, hash mismatch with the recorded sha256: Q2 or Q3 fails, Q = 0. A started run with no export or no result file is Q = 0; an unstarted row is missing. |
| Other events | CC, program change, pitch bend and sysex are allowed and ignored by Q4-Q8; malformed events fail Q3. |
| Q1 | Any unresolved `uncertain` request, any ceiling stop (part 9), or a missing end record fails Q1. On a same-cell rerun after a definitive zero-token refusal the last attempt is scored and attempt 1 is reported. |

Each row gets a positive and a negative planted fixture with hand-computed expected values (b75 §5.3), and a second
implementation for Q4-Q8 and Q10.

---

## Part 6. X1 tool treatment: scientific side

### 6.1 What each option actually answers (I)

| | GEN: curated generation assistance | RDR: six read-and-check tools |
|---|---|---|
| Question | Does giving the model typed musical generators (role-native harmony, melody and rhythm helpers) plus draft-safe reading raise the share of independently qualified complete songs under equal maximum resources? | Given that P+ already gets the inlined song summary and the same validator feedback, does on-demand detail reading and a pre-submission check raise that share inside N = 3? |
| Contrast | model + toolkit vs model alone (system-level) | timing and initiative of checking, plus detail on demand |
| Owner's question | Matches it (13.R5 §5: tools that help generate) | Narrower; a different question |
| Likely effect size | Unknown; could be larger, since tools can supply valid material that fits the window rules | Small expected: P+ gets the summary and the check feedback already; a read call in T spends a turn that P+ can use to revise (b82 M1) |
| Main validity risk | The effect may come from the engines rather than from the model's use of them; Q9 regeneration of reference material (5.1 9d); Q10 lineage; caps and parameter limits; tool-definition tokens under the equal input ceiling | Low ceiling on effect; the contrast is partly turn structure, not information |
| Provenance | Needs `model_selected_tool` lineage and the tool-result log | All notes `model_direct`; Q10 simple |

### 6.2 Which is the stronger contribution (I)

GEN is the stronger contribution if it can be qualified. It answers the owner's question, it tests the feature the
product is built around (typed musical tools offered to the model), and a null or negative result is still
informative about that system. Its estimand must be labelled honestly: "access to a fixed typed generation toolkit",
a system-level comparison, not "the model composes better". A positive GEN result cannot separate the engines'
contribution from the model's selection; the design should say so and should not add an engine-only arm to the paid
study (a 0 USD engine-only descriptive table on the same briefs can give context and is never pooled).

RDR answers a real but narrower question: whether on-demand inspection and self-checking help when the baseline
already has the same facts and the same validator feedback. It is cleaner (simple provenance, no Q9 trap, small
schema load) and lower risk, but likely small in effect, so at the funded n (b82 M9) it would most likely end
unresolved. It is not a test of generation assistance and must not be titled as one.

### 6.3 Qualification conditions for GEN (I; costs from the lead)

GEN is qualified for the pilot only if all of these hold on a 0 USD mock census on the study build:

1. Per role and stage: at most 16 tools per role and 20 strict tools per request, at most 24 optional and 16
   union-typed parameters across a request's strict schemas (V: `role_tools.h:26`, `toolloop.h:20`,
   `structured.h:42-43`).
2. Every tool reads the draft branch or is stateless; none needs an opened file workspace session (the registry
   `score.*` readers do, b70 part 4 §6.1).
3. Side-effect class read or propose only; no project mutation, no file, shell or network capability.
4. No metric leakage, direct or indirect: no `metrics_catalog` or `evaluate_*`, and no generator that ranks or filters
   by guard-family metrics internally (per tool, a handler read stating which metrics, if any, it calls).
5. Q10 lineage works: tool outputs are logged with ids and handler digests; the 5.2 planted cases pass.
6. 9d screen passes: no offered tool reproduces a 9c failing run from R.
7. Deterministic outputs: the same logged arguments and seed give the same output on replay.
8. Route feasibility inside N = 3: a mock path exists in which T can call a generator, incorporate its output and give
   the final answer inside N, with the MG-1101 final no-tool turn counted (b82 M1); worst-case input tokens per request
   with the tool definitions fit the equal input ceiling.
9. Engineering cost within the dependency-closed slice the lead states (adapter work, logs, census). The lead supplies
   this number; research does not estimate it.

### 6.4 If GEN cannot be qualified (I)

- Say so in the design and the status, with the failed condition(s).
- Do not substitute RDR silently, and do not run RDR under GEN's title or question. RDR runs only if the owner
  explicitly accepts it as a different study with its own title ("on-demand reading and checking tools"), question,
  and estimand, before the pilot.
- The preferred path is a 0 USD local feasibility round (mock and, if authorised, local Qwen) on fresh development
  briefs, then a return to design review; keep the money rather than spend 400 USD on a question the owner did not ask.
- One fixed treatment is chosen before the pilot; no switch after any pilot or main-block data.
- No "MCP" wording unless MG-1135 proves parity for the exact selected set; otherwise "typed in-app tools".

---

## Part 9. X2/X3: is the lower-ceiling replay exact? Repair contract points

### 9.1 Code facts at 3190b5597 (V)

1. **No per-song ceiling exists on the fullsong route.** `FullSongOptions::budget` (`SharedBudgetLimits`) is never set
   in `cmdFullSong`; its defaults are 0 = unlimited for calls, tokens and wall time (`parallel_roles.h:35-38`). The
   only USD limits are run or share level: the wire guard's cap over the share's spend file, the key-ring combined cap,
   and `ai::BudgetLimits::maxCost` set to the remaining run cap (`ChainBuilder::build`, `real_validation.cpp:1335-1338`).
2. **Every enforcement layer stops on reservation, before the request, not on booked crossing.**
   - Wire guard: refuses when `committed + inflight + worst > cap`, where `worst` = (input upper estimate + 400) x
     max(input, cache-write rate) + `max_tokens` x output rate; then sets `halted` and every later request in the
     process is refused (`real_validation.cpp:405-427`).
   - `ai` budget preflight: refuses when `used + worst-case request cost > maxCost`, and likewise for requests,
     input, output and total tokens and duration (`src/ai/budget.cpp:400-425`).
   - `SharedBudget::reserve`: refuses when `tokens + reserved + (inputEstimate + maxTokens) > maxTokens`, with
     `inputEstimate` a fixed 4000 on this route (`parallel_roles.cpp:31-52`; `real_validation.cpp` `o.inputTokenEstimate
     = 4000`).
   So b82 M5's condition is confirmed: a replay that re-scores on booked crossing would keep songs that the route, at
   that lower ceiling, would have stopped earlier.
3. **Booked spend is cache-priced, not uncached-equivalent.** `charged` uses input, output, cache-write and cache-read
   rates separately; an unreported usage is charged at `worst` (`real_validation.cpp:476-486`). b75's C is
   uncached-equivalent; that number is not computed anywhere on the route.
4. **Caps are not visible to the model.** The window user turn (`windowRequestText`) holds task, track, role, section,
   bars, instruction and, on repair, issue codes; the system text (`WindowContextProvider::systemFor`) holds the song
   frame, rules, schema and example; neither carries a cap, remaining budget, cost or count. A refused request is not
   sent, so the model never sees a refusal message. No code found that trims `maxTokens` or tool turns to the remaining
   budget (`full_song_workflow.cpp:169-185, 386-388`; `budget.cpp` preflight only refuses).
5. **The per-request log is nearly sufficient for replay.** Each `dispatch` line records `max_tokens`,
   `input_upper_estimate`, `worst_usd`; each `result` line records input, output, cache tokens, `charged_usd`,
   `wall_ms` and `utc` (`real_validation.cpp:455-470, 494-527`). It does not record the uncached-equivalent amount, the
   ceiling state before the request, or which layer would bind; `utc` resolution was not checked (U).
6. **Repair mechanics.** A repair is a fresh single-turn request with the window task and issue **codes** only
   (`i.code`), without the earlier draft (`full_song_workflow.cpp:178-183, 389, 414-415`). A provider or tool-loop
   failure returns an error at once and uses no repair (`:393, 403`); only an unparsable or ingest-rejected answer
   is repaired. After the repairs run out, an object answer is passed on and quarantined and the route continues with
   the next window (`:417`). The tool loop allows 8 provider calls per attempt by default (`toolloop.h`
   `maxIterations = 8`); no MG-1101 final no-tool turn exists at this pin (no match for it under src/include). The
   plan-only variant sends exactly one request per attempt, so the b75 P+ in-attempt check-and-revise turn does not
   exist yet.
7. **Any other failure halts the run.** A non-truncation failure, a refusal stop or an unknown stop reason sets
   `halted` (`real_validation.cpp:531-535`); all later requests in that process are refused.

### 9.2 Verdict on X2 (I)

The 0.5C / 0.75C curve in b75 §3.2 is **not exact as written**. It is a recorded-trajectory truncation sensitivity.
It becomes exact for the recorded path only if all of these hold, each proven on mocks:

- the study route has one authoritative per-song ceiling layer, and its stop rule is stated (reservation before the
  request, as every current layer does) and applied identically in the replay;
- the replay uses the same worst-case formula, the same input estimator, the same uncached-equivalent price table and
  the same "committed before this request" quantity, read from the per-request log;
- ceilings and remaining budget are hidden from the model (true at this pin, fact 4, and must stay true for tool
  results and error text in the study route);
- nothing earlier in the song depends on the ceiling value (no trimming of `max_tokens`, tool turns or final-turn
  timing to remaining budget; true at this pin, must stay true);
- after a stop no request is sent and the song scores Q = 0 (fact 7 gives this per process; one process per song
  keeps a stop from spilling into the next song);
- every ceiling type is re-scored by the same fraction, or the text states that only USD is re-scored (b82 M5).

Under those conditions the replayed outcome at fraction f is: Q_f = 0 if some request i on the recorded path has
committed_before_i + worst_i > f x C (or the analogous token, request or wall test), else Q_f = Q. Because booked spend
only rises, this is exact for the recorded path. It still says nothing about higher ceilings, and wall-clock replay is
exact only for the recorded latencies. Higher-ceiling statements stay out.

### 9.3 Repair contract points for R7/R8 (I)

Ceilings and replay (X2):

1. One per-song ceiling layer for the study (USD uncached-equivalent C, input tokens, output tokens, requests per
   attempt N and per song, wall time), with the stop rule "refuse before dispatch if committed + worst-case of this
   request would exceed the ceiling", written once and used by route and replay.
2. Run, share and key-ring caps are set so they cannot bind before the per-song ceiling during a song; a stop by any
   non-study layer is classified administrative or provider-side (6.7), not a ceiling stop, and reported separately.
3. Per-request log adds: uncached-equivalent worst case and booked amount, committed-before values for every ceiling
   type, the ceiling values' hash (not the values in operator fields), and millisecond timestamps.
4. Hidden-ceiling test: planted sentinel ceiling values never appear in any request body, tool description, tool
   result or error text returned to the model; request bytes are identical between mock runs at C and 0.5C up to the
   replayed stop index.
5. Prefix-equivalence test on mocks: runs at C, 0.75C and 0.5C stop at exactly the replay-predicted request for each
   ceiling type. Planted case: a song whose booked spend stays under 0.5C but one reservation would cross it; the
   replay must stop it.
6. No budget-dependent adaptation anywhere (max tokens, tool turns, final-turn trigger, retries).
7. One process per song, so a halt cannot affect the next song.
8. Reruns after a definitive zero-token refusal: ceiling per attempt, last attempt scored, attempt-1 sensitivity and
   all attempt costs in study spend (b75 §3.3).

Repairs and turns (X3):

9. Repair feedback is the same full issue text (code, path, message, at most 20 lines) in both arms; whether the
   previous draft is included in the repair request is fixed and equal across arms (at this pin it is not included,
   fact 6).
10. One definition of a failed attempt for both arms: an unparsable answer, an ingest rejection, a tool-loop limit
    stop, an invalid final turn and a truncated answer each consume one repair. At this pin a tool-loop failure skips
    the repairs entirely (fact 6), which is an arm asymmetry: T has failure modes that P+ lacks.
11. N = 3 provider requests per attempt in both arms, the MG-1101 final no-tool turn counted inside N; `maxIterations`
    set to give exactly N in T; the P+ in-attempt check-and-revise path built so P+ can use up to N. Both proven by the
    0 USD mock census with its log hash in the protocol (b75 §2.3).
12. The after-exhaustion policy is frozen and equal: continue with the next window (current behaviour, fact 6) or
    halt the song. Repair counts per window are reported as 0/1/2/never, plus "not attempted" for windows after a halt.
13. `--critique 0` and no provider-window subset in the study command (facts F3, F6 of part 5).
14. If N = 3 cannot give both arms a fair path on the no-send fixtures, the design is changed before the pilot; N is
    never raised during the main block.

### 9.4 Open items (U)

- Whether MG-1101, MG-1133 and the P+ feedback path on the study build keep facts 4 and 6 above (hidden caps, no
  adaptation): to be checked on that build, not assumed from 3190b5597.
- The `utc` timestamp resolution in the wire log.
- GEN's engineering cost and census (lead).
