# Research: Stable goldens (MG-651)

Source: RP-170 `docs/lab/eng-support/golden-churn.md` (measured churn, proposals P1-P5, keep-exact list).

## R1 Where to compute the tool digest
- Decision: in the CMake test script, with a write mode of the same script producing goldens.
- Rationale: one implementation of the normalisation; the stdio test already runs in CMake script mode in every preset
  (core-only included) without Python.
- Alternatives: Python comparator (the core-only presets would need Python for MCP tests); duplicating the digest in
  Python and CMake (CMake's JSON writer formats numbers and escapes differently, so digests would drift).

## R2 Digest normalisation
- Decision: SHA-256 of the CMake `string(JSON GET)` serialisation of one tool with all whitespace removed.
- Rationale: CMake re-serialises JSON with jsoncpp layout (indentation, inline short arrays); removing whitespace makes
  the digest independent of that layout. Strings escape control characters, so only whitespace inside strings is lost.
- Alternatives: raw byte slicing of the server line (needs a JSON scanner in CMake, O(n^2)); full tool JSON per line
  (reviewable but ~3 KB lines; the prompt asks for a digest).

## R3 Comparison of tools lines
- Decision: `string(JSON EQUAL)` after replacing the array with `"@TOOLS@"`; all other lines byte-exact.
- Rationale: semantic equality on the one reshaped line; exactness everywhere else keeps protocol shape strict.

## R4 Stale build detection
- Decision: binary mtime versus the newest tracked file in its input set.
- Rationale: VS generator, no Ninja dry run; MSBuild relinks after a touched source, so a rebuilt tree is fresh.

## R5 Pin classes
- Decision: `determinism`, `behaviour`, `input`; determinism values are recorded and must stay present (append-only).
- Rationale: matches existing practice (`regression_tool repin` writes a new version; corpus keeps the previous hash and a
  reason), so a legitimate new version passes and an in-place swap fails.

## R6 Re-pin cause forms
- Decision: product change in the same commit; `Re-pin-cause:` line; added `reason` line in the fixture diff.
- Rationale: RP-170 P4 (a); corpus.json and library headers already carry `reason` fields.
