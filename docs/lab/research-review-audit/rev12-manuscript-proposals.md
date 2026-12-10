# REV-12: proposed manuscript wording for metric documentation

Status: proposals only, 2026-12-09, research/paper worktree. `docs/lab/paper/manuscript.md` was not edited.
Source register: [rev12-metric-validity.md](rev12-metric-validity.md) section 8 (per-metric register) and
[rev12-construct-checks.md](rev12-construct-checks.md). No RC1 output was read. No proposal predicts an RC1 result.

The manuscript was being edited by other passes while this file was written (last commit read: 0ff3208ee). So each
proposal is anchored by quoted current text and section, not by line number. Line numbers given are as read at the
time and may have moved.

Rule for every proposal: metrics are guards, not quality judgements. No proposal adds a quality claim. Each adds a
unit, an invariance, a blind spot or an export loss that the register documents with a source.

## Proposals

### R12-M1. Section 3.7, last sentence: what metrics read, and instrument

- **Anchor (current text, about line 353-356):** "The pitch measures assume twelve-tone equal temperament, major or
  minor functional tonality, chord labels and a regular metre."
- **Proposed addition after it:** "Except the audio descriptors of the built-in preview render, metrics read notated
  values (ticks, MIDI note numbers, velocities), not sound. No metric is declared invariant to a change of instrument,
  and metrics that take the melody from the lead track read track roles, which an imported MIDI file infers from its
  program numbers."
- **Source:** register 8.1 (Instr codes); `src/analysis/metric_relations_data.cpp:138-140` (no program relation);
  `src/analysis/metric_families.h:32-34`; `src/midi/smf.cpp:438-450`; `src/analysis/metric_audio.cpp:1-5`.
- **Why:** REV-12 asks for invariance to instrument. The paper states transposition, tempo and velocity tests (X6) but
  is silent on instrument.

### R12-M2. Section 5.6, accent alignment's velocity failure

- **Anchor (current text):** "Accent alignment also failed velocity invariance, where it had passed in the earlier
  study." and, two sentences later, "(the velocity failure could partly be a serialisation effect)".
- **Proposed addition after the first sentence:** "Its formula, the on-beat minus off-beat mean velocity divided by 64,
  scales with velocity, so a ×0.82 change exceeds the 0.05 tolerance whenever that gap exceeds about 18 velocity steps;
  how many of the 24 pieces had such a gap was not recorded."
- **Proposed change to the parenthesis:** "(the velocity failure is expected from the formula for such pieces, and a
  serialisation effect may add to it)".
- **Source:** rev12-construct-checks.md 3.5 (hand-computed A1: change 0.078 > 0.05); `src/analysis/analysis.cpp:384-409`;
  `src/analysis/metric_relations_data.cpp:121`, `:169`.
- **Why:** the current text offers only serialisation as an explanation. The formula gives a sufficient one.
- **Also:** section 7.3 ("so the velocity failure could partly be a serialisation effect") and section 8.1 (X6
  confounding) should take the same wording if R12-M2 is accepted.

### R12-M3. Section 5.7, name and unit of the five X7 objectives

- **Anchor (current text):** "For each brief, 10 generations (seeds 1-10) were scored on five objectives."
- **Proposed text:** "For each brief, 10 generations (seeds 1-10) were scored on five objectives (chord-tone ratio,
  motif recurrence, groove consistency, role separation and the negative of register collisions; each a ratio from 0
  to 1)."
- **Source:** technical report section 6.7; units from `docs/metrics/metric-registry.json`.
- **Why:** the main text names the objectives nowhere, so a reader cannot tell which constructs X7 compared.

### R12-M4. Section 8.1, construct validity: metrics that read the plan

- **Anchor (current text):** "X2 and X8 scored declared metadata, not attributes realised in the notes."
- **Proposed addition after it:** "Several metrics also read the plan rather than the notes: chord-tone ratio, cadence
  strength and final resolution read the chord map the engines wrote, and the energy fit reads the planned section
  energy, so they measure agreement with the plan."
- **Source:** register 8.2 (harmony.chord_tone_ratio, harmony.cadence_strength, longform.final_resolution,
  longform.energy_arc_fit); rev12-construct-checks.md 3.2 (CT1-map), 3.12, 3.13 (CS-3).
- **Why:** the section already says the X6 passes may reflect what engines place by design. This names the mechanism
  per metric.

### R12-M5. Section 8.2, limitation 16: two export details

- **Anchor (current text):** "so metrics that read them lose or change their input after export and re-import."
- **Proposed addition after it:** "After re-import every section has the default planned energy, so the energy-fit
  metric returns a known middle value (0.5) instead of unknown, and the composite counts it; metrics that read the
  chord map return unknown, and the composite is then a weighted mean over fewer metrics."
- **Source:** `include/midigenesis/core/score.h:73-74`; `src/analysis/analysis.cpp:447-460`, `:734-750`;
  rev12-construct-checks.md 3.4, 3.12 (EA-4).
- **Why:** "lose or change" hides that one change produces a plausible number rather than a missing value.

### R12-M6. CS-1 description (section 10 and the candidate table): unit and limits of E and P

- **Anchor (current text):** "on the note edits needed to reach an acceptable export (E)".
- **Proposed addition in the same paragraph:** "E counts note insertions and deletions, a changed note counting two.
  It is a fixed repair price, not a model of an editor's effort. P and E compare exact note tuples (track, pitch,
  onset, duration, velocity), so a one-step velocity change counts, while tempo, controller and chord-symbol changes are
  not seen."
- **Source:** rev14-new-study-protocol-draft.md section 4 (tuple, no tolerance) and 4.2 (repair price sentence);
  rev10-fidelity-and-oracles.md G03; candidate-studies.md S-12.
- **Why:** the endpoint is named but its unit and blind spots are not; a reader may read E as editing effort.

### R12-M7. Reporting rules for the RC1 slots (apply when RC1 text is written)

These do not change any registered analysis. They are wording rules for the post-run slots.
1. Call the E09 and E11 score "the fitness composite (four metrics)", never "the composite", which in sections 3.7 and
   5.7 means the weight-profile composite (rev12-construct-checks.md 1, finding 1).
2. Where an E10 or E59 composite value comes from an imported MIDI file, state its coverage (the share of weight that
   was known), since native and imported scores are different quantities (rev12-construct-checks.md 3.4).
3. Give every metric value its unit from the register (section 8.6) and the word "diagnostic"; no metric value is
   described as better, worse, richer or more musical.
4. For realised-key results (E10, E11, E29, E52, E56, E57, E63), state that an empty or flat pitch histogram is read as
   C major by the current code, and give the count of such songs if the run reports it (rev12-construct-checks.md 3.1,
   failure mode 1). This is a disclosure. It is post-run.

## Not proposed

- No change to the X6 table values, the 124 or 110 counts, or any RC1 slot text. No new claim about any metric's
  validity: the register documents mechanisms, and construct evidence still exists for only 8 registry metrics.
- Section-number cross-references to the register are left to the integration pass, which decides whether the paper
  may cite audit files.
