# Research: Audibility receipts (MG-3608)

- **R1 Pass rule** - Decision: peak > -60 dBFS, max momentary >= -55 LUFS, at least 3 frames > -60 LUFS, no full-scale
  samples (owner decision 110). Rule values live in an `mg.audibility.rule/2` file; defaults are the decision values.
- **R2 Window** - Decision: attack .. attack + max(gate, 0.4 s) (owner decision 138, rule version 2), so a short note's
  ringing tail counts; version 1 (min(gate, 3 s)) is refused as a rule file and its receipts stay distinguishable.
- **R3 Momentary loudness** - Decision: EBU R128 400 ms blocks every 100 ms; the first blocks reach 0.3 s before the
  attack, so a measured silent pre-roll of at least 0.3 s is required (Codex review: no neighbour tail counts).
- **R4 Fail to unavailable** - Decision: silence, short renders, noisy pre-roll, readback problems, version or template
  drift and a missing FX-state dump give `unavailable`, never `pass` (spec Edge Cases).
- **R5 Receipt identity** - Decision: content-addressed (`<sha256 of body without created_utc>.json`) under the first 16
  hex digits of the cell id (Windows path limit); never overwritten; readers ignore unknown fields.
- **R6 Setup pinning** - Decision: template sha, kit/FX state sha, REAPER version, session FX dump sha, probe binary sha,
  rule version and mix sha are recorded; checks refuse any mismatch and name it (Music evidence 12-15/12-16, Codex review).
- **R7 Key cells** - Decision (owner decisions 140 and 141): `check --keys` proves a key cell only in exactly the stated
  context (mix, shift, CC7, CC11, keyswitch, optional gate within +-1 tick).
- **R8 Operator permit** - Decision: the operator mints the permit; its sha256 is supplied in `MG_AUDIBILITY_PERMIT`;
  expiry within 2 h; agents never mint one.
