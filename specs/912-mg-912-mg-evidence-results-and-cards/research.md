# Research: MG-912

## D1 Entries (shared with MG-911)

- **Decision**: see MG-911 research D1; implemented here first. `title_of`: first line after the heading that starts
  and ends with `**`, stripped of `*`.

## D2 registry.json form

- **Decision**: Python `json.dumps(reg, indent=2, sort_keys=True, ensure_ascii=False) + "\n"`: MG-910's additive
  `pretty-unicode` form (both in this branch; the form lands with whichever feature is implemented first, MG-912).
- **Rationale**: one writer; registry rows may hold non-ASCII titles.

## D3 Registry build details

- **Decision**: rows in experiments-file order; `read_json` returns None on unreadable or invalid JSON (G1
  `readJson`); a result folder is any `E-<number>` folder; `sha256_file` of result and manifest; unknown folders listed
  sorted by name (Python `sorted(results.iterdir())` sorts paths, which equals name order for one folder); `STATUS`
  mapping as evidence.py; problem strings with Python's `repr` of the outcome (`'x'`, `None`) through G1 `pyRepr`.

## D4 Studio renderer

- **Decision**: `runProgram(studio, ["studio","metrics","card","--all", ("--results", files joined by ","),
  ("--markdown", dir, "--overwrite"), "--json"], root)`; stdout parsed as JSON; a start failure, non-JSON stdout or
  missing result is exit 3 `evidence.io.renderer` ("card renderer <name> failed: ..."), `ok: false` is exit 5 with the
  renderer's message. QT_QPA_PLATFORM=offscreen is set once in mg_evidence's environment before the first call.
- **Rationale**: same argv and cwd as Python; the launch helper is the allowlisted one.

## D5 Number handling in the fold

- **Decision**: `round(x, 6)` as Python (correctly rounded: format with 6 decimals via the shortest-repr digit
  string, half-even on exact decimal ties of the double's exact value; implemented by Python's algorithm: repr-free,
  using `%.6f`-style correctly rounded conversion then reparse, which equals Python `round` for doubles); NaN cells
  from null; finiteness checks as `math.isfinite`; `support()` keeps integers as integers.
- **Rationale**: card-results bytes include the rounded partner rho.

## D6 Output forms

- **Decision**: card-results files and index.json use `json.dumps(indent=1, sort_keys=True)` (ASCII): a new additive
  `indent` parameter on the pretty writer (indent 1); validity-summary.md text; results objects compared as canonical
  JSON.

## D7 Oracle and planting

- **Decision**: results oracle calls `results_build`/`results_write`/`results_check` with a patched root; cards oracle
  calls `validity_fold`, `validity_check`, `validity_summary_check` with `--studio` the slot's midigenesis_ws. Planting
  follows Python's `validity_self_test` (copied experiments file and metric cards into a temporary root, planted E41,
  E43, E44 results), on two copies, compared byte for byte.
