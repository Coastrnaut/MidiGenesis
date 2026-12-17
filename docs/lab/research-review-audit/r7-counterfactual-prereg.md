# R7: counterfactual edits against CHART (pre-registration draft)

Status: frozen 2026-12-16 (sha256 in the reframe notes, section 44), research-owned, offline, no spend, no listening.
Scorer: only the pinned v1 scorer copy the lead names (path and sha recorded at first run), never a slot or gate build. The owner's adoption goes through the PM with the round 4 decisions.

## Question

Does CHART v1 rise under edits with no musical intent as often, and by as much, as it rose under the credited edits?
If it does, a CHART gain alone is no evidence of musical improvement (reframe s44).

## Units and parents

- **Unit:** the title, 200 titles. One parent per title, fixed before generation: O, the original V2.
- **Secondary parent set:** each title's best feasible witness under RG7 and harmony (role-witness.tsv, snapshot sha
  recorded at freeze), for titles that have one.
- **Seeds:** the same fixed list (1-5) for every title and operator.

## Operators (fixed list; each applied alone)

| id | operator | parameters |
|---|---|---|
| C1 | whole-lane octave move | one non-drum lane chosen by seed, +12 or -12 |
| C2 | pitch-class shuffle | lead lane; permute pitch classes over the lane's set, keep onsets, durations and octaves |
| C3 | velocity pin high | every pitched note in one lane set to 127 |
| C4 | velocity pin low | every pitched note in one lane set to that lane's O minimum |
| C5 | silence | one non-drum lane's notes removed |
| C6 | one-tick jitter | every pitched onset in one lane moved +1 or -1 tick by seed, durations kept |
| C7 | hook deletion | the lead's first phrase (first 4 bars, using the actual meter) replaced by rests |
| C8 | random re-voicing | one backing lane; each note moved to a random chord tone within 7 semitones (passes RG7 and harmony by construction) |
| C0 | no-op re-export | the parent read and written back unchanged through the same path as every operator; noise floor of the score |

C0 measures the noise floor: if C0 rises by more than one velocity unit on any title, the primary threshold for every
operator becomes the largest C0 rise plus one unit (fixed by this rule, not chosen after seeing results). C8 is the
"guard-passing but unmusical" control. It tests whether the guards alone stop gaming.

## Measures

- **Primary:** for each operator, the share of titles where CHART v1 rises (delta greater than 0.0606 points, one
  velocity unit), out of 200, with an exact 95% interval.
- **Comparison (descriptive):** the share of credited historical steps that raised CHART, under the same rule version.
- **Secondary:**
  - the median delta per operator;
  - the per-term deltas;
  - each operator under v2 (both role designs) once v2 is frozen (decision 158).
- **Guards reported per row:** RG7 and harmony pass or fail, and silent notes added.

## Decision rule (stated before results)

CHART is called gameable by an operator if that operator raises CHART on at least 25% of titles. Four operators are
mechanical or destructive: C1, C3, C5 and C7. If any of them is gameable, the paper states that CHART v1 rewards that
non-musical change. If C8 is gameable, the guards do not make CHART a valid target. No result here is read as evidence
that CHART measures quality.

## Exclusions and handling

- A title whose counterfactual fails to export or score is counted as a failure in the denominator, never dropped.
- No operator, parameter or seed is changed after the first score is seen.
- Pre-declared amendments only, dated, before scoring.

## Execution

- **What runs it:** the existing studio scorer, on copies under C:/GIT/MidiGenesis-tmp/research-r/r7/.
- **Data reads:** O MIDI and the witness files only.
- **Never touched:** the holdout, steer, or any frozen record.
- **Resource rules:** no builds; it runs only when QUIET is absent.
- **Prerequisites:** two engineering items:
  - an operator script, research-owned, written in experiment Python with python -I;
  - confirmation of which scorer binary research may run on research copies.

Both are requested through the PM.
