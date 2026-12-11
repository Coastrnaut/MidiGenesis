# w4-s25: missing and partly done ideas

Slice w4-s25 (19 literature review records, pin f91f77541). 55 ideas: 20 implemented, 18 partly done, 7 ledgered, 6 missing, 4 rejected or superseded. This file lists the 24 missing and partly done rows by theme.

## Export fidelity

- R-IDEA-22500 (partly done): MusicXML still gives every note of a chord one length, merges duplicate pitches and drops velocities and percussion. The drop report exists, but these losses are not yet kept where the format allows.
- R-IDEA-22554 (partly done): the structure check does not add up note durations per measure against the time signature. Duration conflicts are common in published MusicXML, and readers then disagree.

## Brief fidelity, critique and revision

- R-IDEA-22543 (partly done): the LLM's plan is not scored against the brief field by field (key, instruments, form). Only tempo and metre conflicts are recorded.
- R-IDEA-22552 (partly done): the critic copies the brief's constraints but never checks them. The reviser answers a slice's distance from the song's own median, not the brief.
- R-IDEA-22553 (partly done): the studio runs one critique and revision pass. The multi-round loop has no studio control and no per-round draft branches.
- R-IDEA-22523 (partly done): candidate pools of about ten cannot fill a five-objective front. There is no pool-size check or warning.

## Originality screen

- R-IDEA-22534 (partly done): copies that change mode or rhythm are not matched, and no recall figure has been measured for them.
- R-IDEA-22537 (partly done): the overlap score is a share of the reference, so a short exact quotation from a long reference can pass. A rule for short quotations that does not depend on reference length is missing.

## Metrics and their references

- R-IDEA-22521 (partly done): a set-versus-set comparison does not use the between-seed spread to call small gaps inconclusive.
- R-IDEA-22525 (partly done): chord-tone bands are not checked for like-for-like comparison. The metric includes accompaniment, and the human references count melody only.
- R-IDEA-22527 (partly done): cross-part metrics have no shuffled-pairing baseline beside them, so their meaning is unclear.
- R-IDEA-22528 (partly done): no study tests whether rule-based role rhythms coordinate parts better than shuffled pairings.
- R-IDEA-22529 (partly done): 24 of 52 genre profiles cite only "general practice convention" for their tempo and rhythm ranges.

## Provider safety and local runs

- R-IDEA-22514 (missing): the older local plan path sends the request again after a provider error or an invalid plan. This conflicts with the no-automatic-resend rule.
- R-IDEA-22539 (missing): the licence object in a worker's hello message is read but not checked, unlike the licences in extension manifests.
- R-IDEA-22511 (partly done): local run records leave out the hardware, so speed cannot be compared across machines.
- R-IDEA-22512 (missing): the same open weights have not been run both locally and on a hosted endpoint. Without that, locality cannot be separated from the model, precision and serving stack.
- R-IDEA-22517 (missing): fixed per-role budget shares are not compared with an adaptive allocator under one global cap.

## Comparison studies

- R-IDEA-22545 (missing): there is no checked LLM-only arm (direct notes reranked or repaired by the same checks) to compare with plan plus engine at matched samples.
- R-IDEA-22541 (partly done): golden tests pass on both toolchains. Missing is a reported census, across builds and a second machine, showing that recorded LLM plans give byte-identical MIDI.

## Workspace robustness

- R-IDEA-22505 (partly done): an I/O write or fsync failure is only simulated. Disk-full, lock and permission faults are already tested for real.
- R-IDEA-22506 (partly done): the archive does not include a plain description of its tables and revision graph, so another person cannot easily read it.

## Evidence tooling

- R-IDEA-22503 (partly done): reviewer wording proposals are applied by hand. Nothing checks mechanically whether each is applied or pending, or recounts the numbers in its wording.
- R-IDEA-22513 (missing): the integrator ignores a record's verdict_proposed field. A proposed downgrade changes no count until someone edits the record by hand.
