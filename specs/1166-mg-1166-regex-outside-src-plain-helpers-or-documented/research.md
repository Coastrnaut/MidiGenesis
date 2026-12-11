# Research: MG-1166

## R1. Where the steps live
- **Decision**: `include/midigenesis/core/plain_text.h` / `src/core/plain_text.cpp` in mg_core (namespace `mg::text`),
  beside MG-1032's `simple_id`. Tools and tests already link mg_core or can link it; mg_core stays Qt-free.
- **Alternative**: a header in tools/repo_check/helpers (not reachable from src; rejected by FR-015).

## R2. Steps
- `starts_with`, `ends_with`, `split_on(char)`, `trim`, `all_digits`, `all_hex`, `equals`, `is_one_of(list)`, plus
  `between(text, open, close)` for the common "value inside quotes" case. Each has a one-line comment and unit tests.

## R3. CMake replacements
- `MATCHES "^prefix"` -> `string(FIND ... pos)` and `pos EQUAL 0`; `REGEX REPLACE` of a fixed string ->
  `string(REPLACE)`; `list(FILTER ... REGEX)` -> a `foreach` with `string(FIND)`. CMake's `if(... MATCHES ...)` that
  sets `CMAKE_MATCH_n` for real capture may stay on the allowlist.

## R4. Counting
- C++: lines constructing `std::regex`/`std::wregex` or calling `std::regex_match`/`_search`/`_replace`, and
  `std::sregex_iterator`. CMake: `MATCHES` in `if`/`elseif`/`while`, `REGEX` in `string(`, `list(FILTER`,
  `file(STRINGS`. Python: `re.` calls. Comment-only lines and text inside string literals of test data files
  (`tests/**/fixtures`, `planted/`, `*.expected*`) do not count.

## R5. Allowlist identity
- **Decision**: entries keyed by path and enclosing function name (C++ function, CMake `function`/`macro`, Python
  `def`, or `top level`); the counter attributes each use to its enclosing name with simple brace and keyword tracking.

## R6. Docs/lab readers
- **Decision**: take the reader list from MG-1006's trace output; each reader gets a header comment and a row
  (`check`, `reads`, `fails when`) in `docs-lab-readers.md`.
