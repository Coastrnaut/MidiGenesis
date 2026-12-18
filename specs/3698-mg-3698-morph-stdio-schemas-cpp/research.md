# Research: MG-3698

## R1. The wire form between the adapter and the command

- **Decision**: The adapter sends `json.dumps({"arguments": A, "alnum": [...]})` with the defaults. That writes ASCII
  only, keeps key order, uses `\uXXXX` escapes (astral characters as surrogate pairs, lone surrogates as single
  escapes), writes floats with repr, adds `.0` to whole floats, writes NaN, Infinity and -Infinity, and writes big
  integers as digits.
- **Rationale**:
  - This form keeps every distinction the old checks used: Python type (int, float, bool), key order, code-point
    length and lone surrogates.
  - The C++ reader reads exactly this form. It also accepts raw UTF-8, for robustness.
- **Alternatives**:
  - Send the raw request line. Rejected: the dispatch must still parse it.
  - Use `mg::Json`. Rejected: it sorts keys and has no NaN.

## R2. Python's UnicodeEncodeError text

- **Decision**: The first run of consecutive surrogate code points (U+D800..U+DFFF) gives one of two texts:
  - one character: `'utf-8' codec can't encode character '\udXXX' in position N: surrogates not allowed`;
  - several: `'utf-8' codec can't encode characters in position S-E: surrogates not allowed`, with E inclusive.

  Positions count code points.
- **Rationale**: Measured with Python 3.12 on five strings: one lone surrogate, two adjacent highs, a low-high-high
  run, an astral character before a surrogate, and a single low.
- **Alternatives**: Keep the encode in Python. Rejected: equality can be shown, so the check moves.

## R3. Number comparisons

- **Decision**:
  - An integer token is in range only if it fits int64. Every bound is at most 100000, so an overflowing value is out
    of range either way.
  - A float token is parsed with strtod, which rounds correctly like Python.
  - NaN fails every comparison.
  - true and false are neither int nor float for these checks (Python `type(v)`).
- **Alternatives**: Arbitrary-precision integers. Not needed, because the bounds are small.

## R4. Ordering of the morph plan-key check

- **Decision**: It moves into the single morph check, before the temporary folder (clarification 3).
- **Rationale**: The replies are equal for every input whose temporary folder can be written. That is an environment
  condition, never an argument.

## R5. Which binary

- **Decision**: `midigenesis` (`BIN_DIR/midigenesis.exe`, or `midigenesis` off Windows), as the existing `lifecycle()`
  helper does.
- **Alternatives**: `midigenesis_ws`. Rejected: the adapter does not call it today.

## R6. Recorded replies

- **Decision**: The refusal and handshake replies are recorded once from the old adapter, in
  `review_stdio_parity.jsonl`, and compared byte for byte.
  - The non-native tools of the listing are compared with a recorded copy.
  - The five native tools are compared with `midigenesis_mcp`'s live tools/list, as the old adapter derived them.
- **Rationale**: A later native tool change must not break this test, but any adapter-owned byte change must.
