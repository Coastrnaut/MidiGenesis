# Research: Planted-transform suite (MG-675)

No NEEDS CLARIFICATION items remained after /speckit-clarify. Decisions:

- **Plant a copy, not an in-place edit.** Decision: copy a top-voice source passage, transform it and plant it at a
  different bar. Rationale: the detectors of theme T5 (motif finder, development detector, near-duplicate
  representations) look for a recurrence of material; a planted copy gives a (source, occurrence) pair with a known
  relation. Alternative: transform a region in place (gives no pair; rejected).
- **One occurrence per planting, list in the schema.** Rationale: E04 counts positives per (song, transform, size);
  R6-145 needs counts 0..6 later, so the list is kept. Alternative: fixed single object (would need a v2 schema later).
- **Bar-aligned windows, replace target-track notes.** Rationale: keeps the occurrence a clean, monophonic copy that is
  exactly checkable; removal is recorded so the verifier can reconstruct the output. Alternative: overlay without
  removal (mixes planted and original notes; labels ambiguous).
- **Frozen grid with four sizes.** E04 registers 7 transforms x 4 sizes; the grid is documented in the contract and
  versioned by the generator version.
- **Inner-voice size = velocity masking.** The inner-voice transform's defining property is placement in an inner
  voice; the size axis varies how strongly the planted copy is masked (velocity offset 0..-30), which leaves the
  pitch relation exact. Alternative: vary octave (would mix in the transpose axis).
- **Integer-only arithmetic and the portable RandomStream.** Constitution II; MSVC floating point is not used in
  planting so golden bytes are stable across builds.
- **Hash of canonical composition JSON**, not SMF bytes: independent of the SMF export version (RP-178 changed it once).
- **No hint in the output**: planted notes have an empty motif id.

Sources: E04 entry (docs/lab/round6/experiments-r6.md#e04), MG-659 fixture README (seed rule), R6-020/R6-145/R6-094
scope lines in docs/lab/engineering/rounds/round6/round6-plan.md (label fields type, track, bar, beat; answer keys with
track, section, bar range).
