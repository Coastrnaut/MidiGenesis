# Research: RP-164 (X8)

## R1 Can A0-A3 be re-realised on the pinned build?
- Decision: No. Report their stated-attribute adherence as not_estimable; use pinned CLI parser-only proxies.
- Rationale: the recorded report keeps only outcomes O1-O5 and midi_sha256 per A0-A3 cell; the arms live in
  `bench::generateArm` (src/evolution/comparative_benchmark.cpp), reachable only from developer tools (`compare_tool`,
  `real_validation`) that are not part of the pinned build output (only `midigenesis.exe` and `midigenesis_ws.exe`).
  Rebuilding is forbidden.
- Alternatives: rebuild compare_tool (forbidden); score recorded O1-O5 (not stated attributes; available as a recorded
  secondary only, from the MG-286 report itself, not repeated here).

## R2 Why the census needs export-version care
- Decision: Python re-encoder (version 1 and 2) validated by a 100% version-2 self-check.
- Rationale: `bench::midiHash` hashes `writeSmf(compositionToSmf(c, V1))`; the CLI writes the default V2
  (`include/midigenesis/midi/smf.h`: kSmfExportVersion = 2). V2 differs from V1 only by `resolveSameKeyOverlaps`
  (same-pitch overlaps within a track). A probe (P001 seed 2026 claude-direct-mgl) gave CLI sha 94459f5b… equal to the
  recorded hash, consistent with no overlap in that plan.
- Alternatives: compare only overlap-free realisations (kept as the fallback rule).

## R3 Engine fallback difference
- Decision: record fallback/compile notes from stdout/stderr; do not treat them as failures.
- Rationale: the benchmark compiles with `engineFallback = false`; the CLI uses the compiler default. A plan that
  compiles only with fallback would show as census drift; the notes make that visible.

## R4 Scoring conventions
- Decision: X2 scorer (tempo ±1 BPM on first tempo; key tonic pc and mode string; metre string equality); declared key
  (project key field), per the paper convention (argument node C01: the key item scores the declared key, not the
  estimate).
- Stated attributes: tempo hint for all 30 prompts (LLM user text included hints, per real-run-meta.json); key text
  "in <Tonic>[-sharp|-flat] [major|minor|mixolydian]" parsed with a fixed regex; metre only where a fraction is
  written (P021 6/8, P028 7/8).

## R5 Statistics
- Decision: counts for deterministic measures; paired b/c with exact McNemar p (stats.mcnemar_exact) for measure 5,
  labelled exploratory; no intervals, no Holm.
- Rationale: one LLM sample per cell; tuning prompts; earlier build; the lead brief requires counts for deterministic
  outcomes.
