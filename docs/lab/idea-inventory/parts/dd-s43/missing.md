# dd-s43 missing and partly-done ideas (R-IDEA-44300..44327)

## Generation and musical intent
- R-IDEA-44301 (partly done): engine-written leads do not restate whole sections when a section repeats; only THEME reuse does. Section-level repetition is the main gap from the reference songs.
- R-IDEA-44323 (partly done): motif transforms are only partly key-aware (FOLLOW and one diatonic inversion); the MGL transpose transform is in semitones and there is no per-key transform table.
- R-IDEA-44324 (missing): no metre transform, so album motifs cannot be reused in a 3/4 track.
- R-IDEA-44325 (partly done): seeds give no selection signal once hooks are written; no product loop varies hooks or engines instead.

## Recovery of model-written plans and songs
- R-IDEA-44305 (partly done): fixits exist, but plan routes refuse fixable plans instead of applying announced fixes.
- R-IDEA-44307 (missing): no single outcome for a committed song whose later call failed after send.

## Discovery lab
- R-IDEA-44302 (missing): style bands are applied to one-role tracks; the lab needs role-level calibration.
- R-IDEA-44303 (partly done): fingerprint-identical candidates use up evaluation budget and fill ranked rows.

## Run records and evidence tooling
- R-IDEA-44308 (missing): the driver does not keep the attempt ledger complete.
- R-IDEA-44311 (partly done): cells lack per-cell segment settings (binary, effort, protocol, key) and a reached_model flag.
- R-IDEA-44312 (partly done): cell USD is an estimate and builds up across resumed runs; no billed cost per cell.
- R-IDEA-44313 (partly done): the paired-binary dedupe and class rules are research Python; only the intervals are in C++.
- R-IDEA-44314 (missing): the bench does not refuse reused seed labels, and the label also sets the compile seed.
- R-IDEA-44315 (partly done): no C++ validation or test for malformed or cut cells records.
- R-IDEA-44310 (partly done): the repository secret sweep is hand-run over hand-written pathspecs; the holdout-safe listing exists but there is no sweep command.
