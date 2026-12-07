# Research: `studio stats multiverse` (MG-904)

## D1 Specification sample
- Decision: `random.Random(seed).sample(members, k)` via PyRandom::sampleIndices(len(members), k) mapped onto the
  member list (CPython 3.12 sample: set-based selection when n <= setsize, pool otherwise; MG-898 ported both paths);
  one generator across strata in option order; the preregistered spec replaces `take[-1]` when absent; result sorted.
- Rationale: byte-identical selection above 512 specifications.

## D2 Python format specs
- Decision: `.0f`, `.2f`, `.3f` via std::to_chars fixed (correctly rounded, equal to Python); `.3g` via std::to_chars
  general precision 3 with Python's 'g' rules (exponent when exp < -4 or >= 3, two-digit minimum exponent with sign,
  trailing zeros removed, `-0` kept as `-0`); `{s['n']}` integer as decimal.
- Alternatives: printf (locale and CRT rounding risk, rejected).

## D3 html.escape
- Decision: & -> &amp;, < -> &lt;, > -> &gt;, " -> &quot;, ' -> &#x27; (Python html.escape quote=True), in that
  order (& first).

## D4 Declaration hash
- Decision: a Python-compatible compact serializer: objects with keys sorted by code point, separators "," and ":",
  ensure_ascii escapes (\uXXXX lower-case hex, surrogate pairs above U+FFFF, \n \r \t \b \f \" \\ short escapes, other
  controls \u00XX), ints as decimal, floats as repr (`1.0`, `1e-05`, `Infinity` never occurs: declaration numbers are
  finite by validation), true/false/null.
- Rationale: stats.py hashes `json.dumps(decl, sort_keys=True, separators=(",", ":"))`; the int/float distinction of
  the parsed JSON is kept by mg::Json (MG-898 `isPyNumber`/int detection).

## D5 first_seed keys
- Decision: key (0, seed, i) for a numeric non-bool seed, else (1, 0, i); compare lexicographically with Python numeric
  comparison (int vs float compared exactly by value; ties broken by i).

## D6 Unit order
- Decision: `sorted(per_unit)` on str(unit) by Unicode code point = UTF-8 byte order; `str(r["unit"])` of a JSON number
  unit uses Python str (repr for floats, decimal for ints, "True"/"False" for bools).

## D7 Most influential dimension
- Decision: iterate dims in order, skip one-option dimensions, per option the median of non-null estimates (NaN when
  none, dropped), move = max - min when more than one median else 0.0, strict `>` keeps the first maximum.

## D8 File checks order
- Decision: as multiverse_main: declaration readable and names a raw table; raw bytes sha vs `raw_sha256`; manifest
  (when given) listing and sha (E39 texts); JSON parse; schema; validate_multiverse; result.json; frozen estimate.
