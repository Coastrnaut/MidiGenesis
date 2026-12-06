# Research: E56

## R1 Realisation command
- Decision: `studio snapshot --input PLAN --seed S --out F.mid`. Rationale: `studio reproduce` (named by the entry)
  prints `smf_sha256` but writes no file; snapshot writes the same SMF (sha256 equal to reproduce's, probed on the
  slot build), which adherence needs. Alternatives: reproduce only (no file to score) - rejected. Method note.

## R2 Key verdict
- Decision: notes-only realised key (`result.realised_key.key`) vs the sidecar tonic (pitch class) and, where stated,
  the mode family; church modes compared by scale pitch-class set (the same rule as R6-007's score key). Rationale: the
  entry fixes KeyEvidence::NotesOnly; adherence compares realised to the plan key, not to the brief, so the brief
  comparison is computed in corpus.key_met from the realised key string. Alternatives: `plan_vs_brief.key` (declared
  key) - kept only for the X8 declared check.

## R3 A4 re-derivation
- Decision: `studio lab critique-loop --mode a1` (the MG-281 A1 refinement, default budget 24) on the shared direct
  plan with compile seed and seed = the cell seed. Rationale: no mode called a4 exists (probe: `unknown mode 'a4'`);
  the A4 arm is the direct plan plus the MG-281 refinement. Method note.

## R4 Brief file
- Decision: brief_targets v1 (`midigenesis.r6.brief_targets.v1`) with tempo_bpm, metre, and key only when a mode is
  stated ("D minor"); `stated_in_text` = sidecar source is text. Rationale: the format adherence reads; adherence
  reads a bare tonic ("D") as major, so a mode-less key stays out of the brief and both the realised and the declared
  key are judged by corpus.key_met.

## R5 Statistics
- Decision: stats.hodges_lehmann (percentile bootstrap over prompts, 10,000, seed 20261203 = package defaults).
  MG-721 is in another slot; no new helper needed.
