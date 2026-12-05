# Research: Checks batch: UX inventory and capability (MG-844)

## R1 Starting the studio tool without starting processes in C++
- Decision: a `cmake -P` driver starts `mg_studio_tests ux_inventory` with `execute_process` (TIMEOUT, environment via
  `set(ENV{...})`/`unset(ENV{...})`), then calls `mg_repo_check ux-inventory` with the live files.
- Rationale: MG-836 rule (the C++ program starts no process); portable CMake.
- Alternatives: `std::system` in C++ (rejected: shell, non-portable quoting); keeping Python (rejected by the owner).

## R2 Key order and byte-identical JSON
- Decision: a small order-preserving JSON value in the batch (`checks/ux_json.*`) with a writer that reproduces
  `json.dumps(indent=N, ensure_ascii=False)`.
- Rationale: `mg::Json` sorts keys (std::map), so it cannot reproduce Python insertion order.
- Alternatives: change mg_core's JSON (rejected: src/ is out of scope and other code depends on sorted output).

## R3 Regular expressions
- Decision: explicit scanners per pattern with the same leftmost, non-overlapping semantics.
- Rationale: several patterns use lookbehind (unsupported by std::regex ECMAScript) and lazy spans over whole files
  (recursion depth risk in std::regex implementations); scanners are deterministic and portable.

## R4 Python-specific text semantics
- Decision: universal-newline reads, Python `splitlines`, case-insensitive directory sort (Windows Path ordering),
  Python `repr` of string lists, Python `str()` of JSON scalars (`None`, `True`), Python `json` error messages, and
  `OSError` text `[Errno 2] No such file or directory: '<path>'` for missing files.
- Rationale: these strings appear in defect lines that the parity record compares.

## R5 Callers of deleted functions
- Decision: private verbatim copies of `render_md` (generated files check and its test) and `parse_map` (wireframes).
- Rationale: those files belong to MG-840/MG-845 batches; a copy keeps their verdicts with the smallest edit.
- Alternatives: keep the old scripts as libraries (rejected: acceptance requires them gone from `git ls-files`).
