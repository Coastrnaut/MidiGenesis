# Research: MG-911

## D1 Entries in experiments-file order

- **Decision**: `entries.h` returns a vector of Entry in the order of the first `## Exx` heading (Python dict
  insertion order; a repeated id keeps its first position and its last text, as Python's dict assignment), plus an
  id index. Fields as freeze.Entry: `- **Name**: value` lines; weight, family (first word unless empty, `none...` or
  `-`), moves (`_list`), support rule, sha256 of the entry text, number `id[1:]`.
- **Rationale**: families, round-level members and claim-table entries iterate `entries.values()`; G1's
  `entryTexts` returns a sorted map, which would reorder entries out of file order.

## D2 Holm

- **Decision**: `mg::analysis::holm(cells)` with cells `(id string, p or nullopt)`; take `adjusted_p` per position.
- **Rationale**: MG-902 ports stats.holm field by field (governance.r6_stats_parity); FR-002.

## D3 Python number formatting

- **Decision**: `%.6g`: snprintf then Python's exponent normalisation (`e-05` stays two digits; C and Python agree on
  `%g` with at least two exponent digits). Half-even quantize: take the shortest repr digits of the double
  (G1's pyFloatRepr), shift the decimal point, round half to even on the digit string, print fixed with `places`
  decimals (`format(q, "f")`, including `-0.000` for negative values that round to zero, as Decimal keeps the sign).
  Integers (`int` in JSON) use their decimal string. `str(v)` for cells: Python repr of floats, `True`/`False`,
  `None` (G1 `pyRepr`), lists as `_cell` joins.
- **Rationale**: `Decimal(repr(v))` is exactly the shortest decimal; string rounding avoids binary error.

## D4 Patterns without std::regex lookbehind

- **Decision**: hand scanners for: inventory row split on unescaped `|`; `^(#+)\s+(C\d\d)\s+-\s+(.*)$`;
  `holm_p\s*<=?\s*([0-9]*\.?[0-9]+)`; DRIFT_OPEN, DRIFT_NUM, DRIFT_TOKEN, DRIFT_NUMERAL (lookbehind on `\w . -`),
  DRIFT_COMMENT (lazy), DRIFT_HEADING; ASCII classes as Python's `\d`/`\w`/`\s` restricted to the text (manuscript
  and inventory are Markdown; non-ASCII digits are treated as Python does by a Unicode `\d`/`\w` check shared with
  MG-910's volatile scanner).
- **Rationale**: exact Python semantics including lookbehind.

## D5 JSON forms and outputs

- **Decision**: family-table.json and claim-table.json in G1 `pretty` (Python `dumps`, ASCII); claim-table.md,
  fragments and numbers.md as UTF-8 text; results objects as Python's printed dicts (compared as canonical JSON).

## D6 Oracle and planting

- **Decision**: tests/evidence/claims/oracle.py and tests/evidence/tables/oracle.py call `claims_main`,
  `tables_main` and `drift_main` with `--root`/`--out` on a copy (drift with `--manuscript`/`--tables`), capture
  stdout, exit and the written files; the CMake scripts plant a synthetic root (experiments file with 9 entries in
  non-sorted order, frozen.json with the rules hash, claim-table rules, inventory, result folders, table specs,
  manuscripts) and compare the two copies byte for byte, hashing the read-only files before and after.
