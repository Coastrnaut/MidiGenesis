# Contract: core JSON precision (MG-1024)

## include/midigenesis/core/json.h (class mg::Json)

- `struct Limits { ...; bool strictIntegers = false; bool strictUtf8 = false; };` (new fields last)
- `static Result<Json> parseStrict(std::string_view text);` = parse with default limits and both switches on
- `Result<std::int64_t> asIntExact() const;` Int -> value; otherwise `json.not_int` "not an integer value (<type>)"
- `static Result<Json> fromUint64(std::uint64_t);` > INT64_MAX -> `json.int_range` "unsigned value above the signed
  64-bit maximum"
- unchanged: `parse`, `dump`, `asInt`, every constructor's behaviour

Error message suffix for parse errors: ` at offset <N>` (zero-based byte offset).

## include/midigenesis/core/text.h (namespace mg::text, MG-1023 header)

- `bool isValidUtf8(std::string_view);` strict (no overlongs, surrogates, > U+10FFFF, truncated)
- `std::size_t firstInvalidUtf8(std::string_view);` offset of the first bad byte, `std::string_view::npos` if valid

## include/midigenesis/mgl/ast.h

- `bool isValidUtf8(std::string_view)` unchanged declaration; forwards to `mg::text::isValidUtf8`.

## Tests (CTest names)

| Test | Covers |
|---|---|
| core.util_json_int | FR-001, FR-003..FR-006, SC-001, SC-002 |
| core.util_json_utf8 | FR-002, FR-003, FR-007, SC-001 |
| core.util_json_order | FR-008, SC-003 |
| core.util_float_repr | FR-009, SC-004 |
| existing JSON/MGL/repo_check tests | FR-010, SC-005 |
