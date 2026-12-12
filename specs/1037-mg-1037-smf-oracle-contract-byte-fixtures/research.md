# Research: MG-1037

## R1 Where do refusal offsets go?
- Decision: fields on the oracle's error object plus a new `--check` mode; `what()` and `--dump` unchanged.
- Rationale: `governance.r6_oracle_smf_parity` compares `smf dump FAILED: <reason>` and the self-test line exactly
  (OracleSmfParity.cmake, parity-baseline.json); appending offsets would break 23/23.
- Alternatives: append offsets to the reason (breaks parity); re-baseline parity (rewrites a recorded MG-861 verdict).

## R2 Fixture format
- Decision: hand-typed hex listings are the source of truth; committed `.mid` files are produced once by the oracle's
  `--hex2mid`; a sha256 manifest pins both.
- Rationale: plan entry says "byte fixtures"; MG-1102 reads `.mid` files from this folder; hex text is reviewable and
  recountable (S6 G14 is itself a byte listing); no Python and no product writer involved.
- Alternatives: bytes only in C++ source (not readable by MG-1102 as files); CMake writing binary (no portable way to
  write 0x00 bytes).

## R3 Tuple layer placement
- Decision: new `tuples.h/.cpp` in `mg_oracle_smf`, standard library only (H10 section 2 "new source file in the
  mg_oracle_smf target").
- Rationale: MG-1102's own oracle target reuses the source file; keeps smf.cpp's parity surface small.

## R4 Track identity
- Decision: key on the first FF 03 text; index recorded; `track_id_ambiguous` for missing or duplicate names among
  note-bearing tracks (fold register ruling, PM relay about 20:00). Scoring the file invalid is MG-1102's (S6 ruling 1).

## R5 Tempo and meter in tuples output
- Decision: printed apart, ticks scaled to 480 by the same rule; a remainder sets `ppq_not_integral` on the
  conductor track.
- Rationale: H10 item 4 ("report the tempo and metre maps apart"); same scaling keeps T1/T2 identity.

## R6 Mutation run
- Decision: seed 1037, 64 single-byte XOR mutations per fixture, 32-bit LCG (Numerical Recipes constants), in process.
- Rationale: bounded, deterministic, no clock; a crash aborts the process and fails the test.

## R7 Independence and provenance
- The author did not read `src/midi/smf.cpp` or `include/midigenesis/midi/smf.h` for this feature (H10 R2). Expected
  values come from S6 and H10 text or are counted by hand in the hex listings.
