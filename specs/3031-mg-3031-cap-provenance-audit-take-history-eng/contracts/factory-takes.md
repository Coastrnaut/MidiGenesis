# Contract: factory takes (MG-3031)

```cpp
namespace mg::orch::factory {
inline constexpr const char* kTakesSchema = "mg.factory.takes/1";
struct TakeEntry { int attempt; std::string kind, state; std::optional<std::string> path, sha256;
                   std::optional<std::string> reason; std::vector<std::string> details; };
struct TakeHistory { std::vector<TakeEntry> attempts; bool clean = true; Json toJson(const std::string& song) const; };
// Errors: factory.io (not a folder).
Result<TakeHistory> takeHistory(const std::string& songDir);
}
```

CLI: `midigenesis factory takes SONG [--json]`. Text: one line per attempt
(`attempt N take attempt-N/song.mid <sha>` or `attempt N no take <code> [details]`). Exit 0 clean, 5 not clean
(stderr `error: [factory.take.<code>] attempt N ...` for the first), 2 usage, 3 I/O.
