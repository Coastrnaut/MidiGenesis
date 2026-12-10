# Research: MG-1046

R1. Corpus content. Decision: 12 short structured briefs (key, mode, metre, tempo, section plan with bar counts, role
list, one-line mood) written for the project, covering 3/4, 4/4 and 6/8, major and minor, 2-5 sections; 8 dev, 4
withheld. Rationale: enough variety for the diagnostics; public text; no copying.

R2. Corpus hash. Decision: sha256 over the canonical JSON (sorted keys, no whitespace) of the corpus without its
`sha256` field. Rationale: same canonical form as the MG-1042 definitions.

R3. Diagnostics. Decision: as spec Clarifications; section bounds from the brief's section plan in ticks at PPQ 480;
roles from the track names the baseline writes. Rationale: independent of the candidate's code; counts are exact.

R4. Planted operation. Decision: `planted_boundary/1` wraps the baseline and (a) extends the last melody note of
each section by one beat, (b) shifts the first drum onset of each section by PPQ/8. Compiled under the test-only
operation table flag. Rationale: deterministic, known counts (one per section).

R5. Evidence-level rules. Decision: table in data-model; `technical` limits use cases to the comparison's roles;
`owner_listening` needs packet key sha256 and judged pairs >= 1; `study` needs a registration id. Rationale: AC04.

R6. Write-once. Decision: write to a temp name then rename to `<sha256>.json`; refuse if the target exists with
different bytes (identical bytes is a no-op). Rationale: matches MG-1044 atomic writes.
