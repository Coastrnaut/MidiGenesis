# Research: `studio stats power` (MG-903)

## D1 Gaussian draws
- Decision: `PyRandom::gauss` of MG-898 (CPython 3.12 Box-Muller with the cached second value: `x2pi = random() *
  TWOPI`, `g2rad = sqrt(-2 log(1 - random()))`, z = cos(x2pi) g2rad, next = sin(x2pi) g2rad) through pymath.
- Rationale: power_wilcoxon and power_sign call `rng.gauss(effect, 1.0)` n times per replication; the cache spans
  replications, so one generator object per call, as stats.py.
- Alternatives: a fresh normal generator (different draws, rejected).

## D2 Binomial coefficient times float
- Decision: `math.comb(n, d)` as PyInt, converted with PyInt::toDouble (CPython PyLong_AsDouble: round half to even,
  OverflowError "int too large to convert to float" at 2^1024), then multiplied left to right as Python does
  (`(comb * pd**d) * (1-pd)**(n-d)`).
- Rationale: exact equality; the overflow is part of stats.py's behaviour for large n (McNemar n search to 2000).

## D3 Text matching
- Decision: a small hand-written matcher per size_entry pattern (`\bn = (\d+)`, `one-sided alpha ([0-9]*\.?[0-9]+)`,
  `\bd ([0-9]*\.?[0-9]+)`, `\bicc ...`, `cluster size (?:m = )?(\d+)`, `p_b ...`, `p_c ...`, `half-width\s*(?:<=|of|
  is)?\s*([0-9]*\.?[0-9]+)`), first match from the left as `re.search`, with Python's `\b` on ASCII word characters
  and Unicode handled by decoding UTF-8: a non-ASCII code point is a word character when it is a letter of the
  Latin-1 Supplement, Latin Extended-A/B, Greek or Cyrillic blocks (U+00AA, U+00B5, U+00BA, U+00C0-U+024F except
  U+00D7 and U+00F7, U+0370-U+03FF except U+037E and U+0387, U+0400-U+0481, U+048A-U+04FF); dashes, quotes and math
  symbols are not, as in Python.
- Rationale: std::regex ECMAScript `\b` treats non-ASCII bytes as non-word; the hand matcher keeps Python's result on
  UTF-8 letters next to the pattern. Parity over every entry proves it.
- Alternatives: std::regex (rejected, word-boundary difference); a full regex port (too large).

## D4 Number parsing
- Decision: `float(group)` as a correctly rounded decimal parse (std::from_chars), `int(group)` as an exact integer
  (refused above int64 range with exit 1 oracle_error; stats.py would accept, never seen in entries).

## D5 Whitespace and case
- Decision: `" ".join(t.split())` over ASCII whitespace (\t\n\v\f\r, space, \x1c-\x1f) and the UTF-8 encodings of the
  Unicode whitespace str.split uses (U+0085, U+00A0, U+1680, U+2000-U+200A, U+2028, U+2029, U+202F, U+205F, U+3000);
  lower() on ASCII letters only.
- Rationale: the patterns are ASCII; non-ASCII lowercasing cannot create or remove an ASCII match (one exception, the
  Kelvin sign lowering to k, does not occur in the experiments file: checked by the parity test over every entry).

## D6 Float formatting in freeze_problem
- Decision: `f"{power:.3f}"` via std::to_chars fixed precision 3 (correctly rounded, half-even on the exact binary
  value, equal to Python's format).

## D7 Entry text source
- Decision: read the file as bytes, CRLF to LF, split at `## E<digits>` lines as entry_texts, fields by
  `^- \*\*(.+?)\*\*: (.*)$` (first `**: ` after the opening `- **`), values stripped as Python `strip()`.
