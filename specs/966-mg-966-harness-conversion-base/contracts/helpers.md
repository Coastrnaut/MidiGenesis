# Contract: tests/harness helpers (namespace mgh, library mg_test_harness)

- `RunResult run(const RunSpec&)`: RunSpec {program, args, extra env, working dir, timeout seconds, stdin text};
  RunResult {exit code, stdout, stderr, timed_out, start_failed, starts}. Retries a start failure with empty output, at
  most 3 starts.
- `Session open(const RunSpec&)`: child kept running with pipes; `writeLine(text)`, `std::optional<std::string>
  readLine(timeout seconds)` (stdout, LF-terminated, CR stripped), `closeStdin()`, `int wait(timeout seconds)`
  (kills on timeout and reports it), `stderrText()`; the destructor kills a still-running child (no orphan holds a
  workspace lock).
- `PlantedFolder`: creates a fresh folder under the test's work dir, `add(rel, bytes)`, `copy(rel, from)`, `path()`;
  refuses absolute or `..` relative names.
- `std::string sha256Hex(bytes)`, `sha256File(path)`.
- `JsonValue parseJson(text)` (throws `JsonError` with offset), `std::string canonical(const JsonValue&)`,
  `std::optional<std::string> firstDifference(a, b)` returning a JSON pointer and both values.
- `Report r("<name>")`; `r.check(cond, "<assertion id>", "<message>")`; `r.equal(a, b, id)`; `int r.finish()` prints
  `FAIL <id>: <message>` per failure and `<name>: OK checks=<n>` only when no check failed; returns 0 or 1.
- No product header, no product library, no Qt.
