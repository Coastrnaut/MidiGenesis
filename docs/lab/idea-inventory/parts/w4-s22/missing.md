# w4-s22 missing and partly-done ideas

Slice: the round-3 literature reviews review-round3-C01.json to review-round3-C18.json, read at pin f91f77541.
Missing: 5. Partly done: 25.

## Agents, edits and validation
- R-IDEA-22212 (missing): no music test compares specialised role agents with one agent following the same roles at a matched budget.
- R-IDEA-22214 (partly done): edits that are each valid but clash musically when combined are not yet tested as semantic conflicts.
- R-IDEA-22216 (partly done): commits are bounded by locks, but it is not stated which edit path is bounded by bar range and track or note id.
- R-IDEA-22218 (partly done): the docs do not yet state that validation rejects broken rules but does not make an accepted proposal correct.
- R-IDEA-22219 (partly done): per-step inputs and outputs exist, but there is no summary of long agent logs that helps someone find the faulty step.
- R-IDEA-22223 (partly done): repairs are confined to the located span, but no one measures how often that span is the real fault.
- R-IDEA-22205 (partly done): no music study compares an external validator's feedback with the LLM's own self-critique.
- R-IDEA-22217 (partly done): the product's own tool failure modes are recorded but not reported beside the literature.

## Privacy, providers and portability
- R-IDEA-22241 (missing): local-versus-remote comparisons do not require the same minimised payload in both arms.
- R-IDEA-22235 (partly done): payloads are minimised, but whole content classes are not yet left out in preference to scrubbing free text.
- R-IDEA-22242 (partly done): hidden reasoning token counts reported by the provider are not labelled as unverifiable.
- R-IDEA-22232 (partly done): no test shows a portable archive opening and being reused on another machine.

## Metrics, selection and optimisation
- R-IDEA-22204 (partly done): a looping guard exists, but structure claims can still rest on a repetition index that rewards naive loops.
- R-IDEA-22250 (partly done): there are band guards, but no pool-size limit, pessimistic selector or unscored endpoint for best-of-N.
- R-IDEA-22251 (partly done): selection keeps diversity, but optimisation loops have no explicit unscored-diversity guard.
- R-IDEA-22252 (partly done): a policy for unknown values exists, but the effect of missing values on rankings (E11, MG-782) has not been measured.
- R-IDEA-22257 (partly done): per-region elites are only an opt-in research candidate, not the default selection.
- R-IDEA-22260 (partly done): the chord-tone ratio has a band, but non-chord tones are not typed by approach (passing, neighbour, suspension).

## Melody, rhythm and part writing
- R-IDEA-22203 (partly done): phrase ends are marked by long notes and cadences; rests are not yet used as a phrase-end cue.
- R-IDEA-22262 (missing): no test measures whether per-part pitch ranges reduce crossings and collisions in generated songs.
- R-IDEA-22265 (partly done): onset alignment exists, but there is no shuffled-pairing reference for cross-part rhythm.
- R-IDEA-22266 (partly done): swing is a fixed setting; no default depends on tempo and no onset band suits contrametric styles.
- R-IDEA-22267 (partly done): systematic groove patterns exist, but there is no soloist downbeat-delay pattern and no cap on random offsets.

## Song structure and seams
- R-IDEA-22270 (partly done): cadences are checked at seams, but there is no named per-style convention set a person can switch on.
- R-IDEA-22271 (partly done): TENSION is realised or flagged, but adherence to the tension curve on realised output waits on E03 (MG-784).
- R-IDEA-22273 (partly done): seam checks use the plan's exact boundaries, with no tolerance window for boundary ambiguity.

## Paper record upkeep
- R-IDEA-22263 (missing): RP-094 has a placeholder title, the RP-094..097 acceptance tests nothing, and RP-132's title states the original claim.
- R-IDEA-22274 (missing): RP-105's title still quotes the superseded C17-R4 wording.
- R-IDEA-22279 (partly done): RP-135's title still says "retaining diversity", and the C18 status line does not mention the album layer that has shipped.
- R-IDEA-22228 (partly done): the C07 SeraEdit licence wording still says "CC BY 4.0 article; code MIT" in four places.
