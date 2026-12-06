# Research: Operator transcript as hash-chained evidence (MG-737)

## R1 Chain construction
- **Decision**: each record stores `prev_sha256` (previous record's `sha256`, 64 zeros for the header) and `sha256` =
  sha256 of its canonical JSON (sorted keys, compact separators, UTF-8) without the `sha256` field; the last hash is
  also written to `chain-head.txt`.
- **Rationale**: the linear hash chain of Schneier and Kelsey (1999, doi:10.1145/317087.317089) without the keyed part:
  any deletion, insertion, reorder or edit changes a link; the head file catches tail truncation and appended forgeries.
- **Alternatives**: HMAC or signatures (rejected, Q3: the operator must not hold a key); a Merkle tree (no benefit for
  an append-only sequential log).

## R2 Where the first failure is reported
- **Decision**: the verifier walks records in order and reports the first record whose sequence, canonical form,
  own hash or `prev_sha256` fails; a head mismatch is reported at the last record.
- **Rationale**: deterministic location for the planted cases (delete k -> k, swap k/k+1 -> k, edit k -> k, edit and
  rehash k -> k+1 or the head).

## R3 Redaction patterns
- **Decision**: fixed patterns: `sk-ant-` prefix; `sk-` + 20 or more key characters; `Bearer ` + token; any value of an
  option named api-key, key, token, password, secret (with or without prefix such as `--claude-api-key`); a run of 40
  or more `[A-Za-z0-9+=_-]` characters with upper, lower and digit that is not 40/64 hex; `AKIA` + 16 upper/digits.
  Match -> exit 5 `op.validation.secret_like`, before any child or record.
- **Rationale**: redaction, not access control (spec); false refusals acceptable, false accepts are not; paths contain
  `/`, `.` or `:` and fall outside the run class.
- **Alternatives**: masking the value and continuing (rejected: a command with a secret should not run under the
  wrapper at all).

## R4 Build identity
- **Decision**: from `<program> --version --json`: `sourceCommit`, `buildType`, `compiler`; `preset` = the configure
  preset of CMakePresets.json whose `binaryDir` (with `${sourceDir}` = the repository) contains the binary folder, else
  null; `binary_sha256_info` = sha256 of the executable, informational only (MSVC binaries embed paths and link times).

## R5 Output files
- **Decision**: snapshot (relative path -> size, mtime_ns) of the child's working folder before and after the child;
  new or changed files are hashed in sorted order; no content stored. Studio script transcripts (R6-070) appear only
  here (Q2).

## R6 Schema validation
- **Decision**: JSON Schema 2020-12 subset (`type`, `const`, `enum`, `pattern`, `required`, `properties`,
  `additionalProperties`, `items`, `minimum`, local `$ref`), one `$defs` entry per record kind selected by `kind`;
  every string property has `pattern`, `enum` or `const` (checked by the schema test).
- **Rationale**: standard library only; no jsonschema package.

## R7 Compatibility with MG-729
- **Decision**: verbs, exit codes, replay and plan semantics unchanged; replay does not refuse a broken chain (verify
  does), so the MG-729 replay tamper cases keep their outcomes; plain `op verify` on a version 1 transcript adds the
  chain and schema checks (a deleted record is still `chain_broken`).
