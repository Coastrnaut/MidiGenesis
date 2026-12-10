# Contract: runBounded (MG-1027)

```text
namespace mg::platform {
enum class RunKind { Exited, Timeout, StartFailed, OutputCap };
struct BoundedOptions { double timeoutSeconds = 120.0; std::size_t maxOut = 16u << 20; std::size_t maxErr = 16u << 20;
                        std::optional<std::filesystem::path> cwd; std::optional<std::string> stdinText;
                        std::optional<std::filesystem::path> stdinFile;
                        std::vector<std::pair<std::string, std::string>> env; };
struct BoundedResult { RunKind kind = RunKind::StartFailed; std::optional<int> exitCode; std::string out, err;
                       bool truncated = false; std::string message; };
BoundedResult runBounded(const std::string& program, const std::vector<std::string>& args,
                         const BoundedOptions& options = {});
const char* runKindName(RunKind);  // "exited", "timeout", "start_failed", "output_cap"
}
namespace mg {  // include/midigenesis/core/run_json.h, header-only
struct BoundedJson { platform::BoundedResult run; Result<Json> json; };
BoundedJson runBoundedJson(const std::string& program, const std::vector<std::string>& args,
                           const platform::BoundedOptions& options = {});
}
```
Never throws. The whole child tree is stopped on timeout, and any process left in it after a normal exit is stopped
when the run ends. A Windows loader failure (0xC0000142 / 0xC000012D, no output) is start_failed with exitCode kept.

## CTest
| Test | Child mode | Expected |
|---|---|---|
| core.util_run_bounded_exit | exit3 | exited, 3, out "x" |
| core.util_run_bounded_timeout | tree_sleep (2 s limit) | timeout, no code, child and grandchild gone |
| core.util_run_bounded_json | badjson | exited 0; json fails with json.truncated |
| core.util_run_bounded_cap | flood_err 64 (1 MiB limit) | output_cap, err size 1048576, truncated, code reported |
| core.util_run_bounded_start_failed | missing program | start_failed, message names program |
| core.util_run_bounded_args | echo_args / cat_stdin | arguments and stdin (text and file) unchanged |
| evidence.r7_endpoint_poller + evidence exec/bound tests | poller | unchanged records |
