# Contract: core errors, exit codes and text helpers (MG-1023)

All in namespace `mg` sub-namespaces, header-only, Qt-free, no I/O, never throw.

## include/midigenesis/core/errors.h — namespace `mg::err`

- Constants: `kIoNotFound = "io.not_found"`, `kIoTooLarge`, `kIoRead`, `kIoWrite`, `kIoRename`, `kJsonDuplicateKey`,
  `kJsonIntRange`, `kJsonUtf8`, `kProcStart`, `kProcTimeout`, `kProcOutputCap` (`std::string_view`).
- `kFamilies` = {"io", "json", "proc"}; `kRegisteredCodes` (array of the 11 codes, append-only).
- `bool isWellFormedCode(std::string_view)`; `bool isRegistered(std::string_view)`.
- `mg::Error makeError(std::string_view code, std::string message)`.
- `bool inFamily(const mg::Error&, std::string_view family)`: true iff `code` starts with `family + "."`.
- `mg::Error withContext(mg::Error, std::string_view context)`: message becomes `message + ": " + context`
  (`context` alone when the message is empty); code unchanged.
- `template <class T> T valueOr(const mg::Result<T>&, T fallback)`.

Convention text (header comment, FR-004) is the single written statement of the rule.

## include/midigenesis/core/exit_codes.h — namespace `mg::exitcode`

- `kOk=0, kInternal=1, kUsage=2, kIo=3, kParse=4, kValidation=5, kExport=6, kRefused=7, kConsentRequired=8,
  kBudget=9, kProviderFailure=10` (`inline constexpr int`).
- `struct Row { int code; std::string_view key; }`; `kTable` (11 rows); `kRepoCheckTable` (0 ok, 1 defects, 2 error).
- `constexpr std::string_view keyOf(int code)` ("" when absent); `constexpr bool agrees(int code, std::string_view key)`
  (aliases: `generation` -> `export`).
- `std::vector<std::string> disagreements(std::string_view table, const std::vector<Row>&)`: one line
  `<table>: <code> <key>` per row that is not in the canonical table or carries another key (used by the test,
  including planted mismatches).

## include/midigenesis/core/text.h — namespace `mg::text`

`asciiLower(std::string_view) -> std::string`; `trim(std::string_view) -> std::string`;
`split(std::string_view, char) -> std::vector<std::string>`; `join(const std::vector<std::string>&,
std::string_view sep) -> std::string`; `replaceAll(std::string, std::string_view from, std::string_view to) ->
std::string`; `crlfToLf(std::string_view) -> std::string`. Semantics: research.md R6.

## Boundary mappings

- `tools/evidence/error_map.h`: `mgevidence::EvidenceError fromHelperError(const mg::Error&)` (returns, never throws);
  mapping in research.md R5.
- `tools/repo_check/repo_check.h`: `int exitForHelperError(const mg::Error&)` -> `kExitError`.

## Tests (CTest names)

| Test | Covers |
|---|---|
| core.util_errors | FR-001..FR-004, SC-001 |
| core.util_text | FR-009, SC-005 |
| core.util_exit_table_agree | FR-005..FR-007, SC-002 (real tables pass, 2+ planted mismatches fail) |
| core.util_error_boundaries | FR-008, SC-004 |
| existing core.r6_studio_exit_codes, core.r6_exit_table_unified, catalog and MGL CLI tests | FR-011, SC-003 |
