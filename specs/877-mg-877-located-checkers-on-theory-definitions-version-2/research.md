# Research: MG-877

## R1 Cadence side without touching the seam code map
- Decision: new file `checkers_cadence_v2.cpp` wraps `checkCadences` (MG-753, unchanged) for definitions version 2:
  MG-885 guard V2, `pre/1` on a copy of the composition for declared performed input, refusal without it.
- Rationale: checkers_harmony.* are hashed by the frozen seam contract; editing them needs an owner deviation. V5-V8 and
  V11 do not change `cad.type` (the TD 11 top reading already takes the last onset of the final span, so
  `cd.pac_appoggiatura_nct` is PAC under version 1 code); only V13 concerns the cadence checker.
- Alternatives: edit checkers_harmony.cpp behind a version flag (needs seam deviation; rejected); skip the cadence V13
  (leaves MG-725 #3 half done; rejected).

## R2 `sep/1` in the voice-leading checker
- Decision: implement `sep/1` in MG-877 for the voice-leading checker (version 2 only); the cadence scope part stays
  MG-890 (seam deviation 3).
- Rationale: disposition row MG-725 #10 names `sep/1` and MG-877; the voice checker is outside the seam code map. The
  helper is public so MG-890 reuses one implementation. Reversible lead decision (the lead brief said "sep/1 is
  MG-890"; that feature's scope is the cadence checker only).

## R3 Readings where the text leaves a choice
- Decision: follow the version 2 text and amendment A1; where it leaves a choice use the same reading the reference
  protocol records (RD-V2-1..7): V5 note at tc - 1 or V8 item 2 last tendency onset; V8 between-notes counted from n
  skipping notes of n's pitch; V6 persistence to the first later onset or note end where the pair is not inverted or a
  voice is silent; `sep/1` rank among notes sounding at each onset, line notes truncated at the next line onset;
  `pre/1` snaps onsets and ends, keeps a minimum grid length, bridges rests < PPQ/4 and snapping overlaps <= PPQ/16.
- Rationale: product and reference must agree (FR-010); written from the definitions text and the protocol, never from
  reference code (B5).

## R4 Version 1 identity
- Decision: every version 2 behaviour is behind `definitionsVersion == 2`; JSON writers add new fields only for
  version 2. Existing tests run unchanged as the identity proof, plus a byte comparison of v1 reports in the new test.

## R5 CLI
- Decision: no CLI change (E51 version 2 secondary is later; `src/cli/studio_theory.cpp` pattern counts are part of the
  seam held-out guard).
