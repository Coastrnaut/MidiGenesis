# Research: MG-1018

## R1 Digest over CRLF-folded bytes
- Decision: manifest SHA-256 = SHA-256 of the file bytes with CRLF replaced by LF; embed the working-copy bytes.
- Rationale: Windows checkouts use `core.autocrlf=true` (seen in this slot: `i/lf w/crlf`), so the embedded bytes are
  CRLF on Windows and LF on Linux/macOS today. Folding keeps one manifest valid on every platform and keeps each
  platform's embedded bytes identical to before (Windows byte-identity rule).
- Alternatives: `resources/** -text` (changes Windows embedded bytes); digest of raw bytes (manifest differs per
  platform).

## R2 Validation before any write
- Decision: parse and check every row, collect all errors, and `message(FATAL_ERROR)` before any `file(CONFIGURE)`;
  the script mode writes into `OUT` only after the same check.
- Rationale: AC06 "no partial registration".

## R3 Hex conversion of CRLF for hashing
- Decision: `file(READ f content)` then `string(REPLACE "\r\n" "\n")` and `string(SHA256)`. The resources are text
  (JSON, SVG) without NUL bytes; a NUL byte is refused as "binary resource not supported for mode embed" is not needed
  now (no binary resource), recorded for later.

## R4 Prompts
- Decision: keep prompts as C++ catalogue entries; add `requirePrompt(id, version)` returning
  `Result<const PromptEntry*>` with `orch.prompt.unknown`. Existing digests in prompt_kit_check stay the oracle.

## R5 Build record
- Decision: `buildInput` returns true for any path under `resources/` and keeps the MG-769 amendment-001 docs paths.
- Rationale: every file under resources/ is a configure input (manifest included); old records keep their meaning.

## R6 MG-1006 divergence
- Decision: do not merge G2; all readers of the three moved files are literal paths (git grep), documented in the spec.
