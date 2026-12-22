# Contract: result summary context (MG-2527)

```cpp
struct EarlierDecision { OutputOutcome choice; std::string rationale; ws::UtcTime at; };
// OutputLine gains:
std::optional<std::string> note; std::vector<int> bars; std::vector<EarlierDecision> earlier;
std::optional<std::string> supersedes; std::optional<EarlierDecision> supersededDecision;
// Bar numbers named by "bar N" / "bars N[-M]" markers in text, ascending, unique.
std::vector<int> barMarkers(std::string_view text);
```

Text appended to `OutputLine::text()` in this order, each only when present:
1. ` Person's note: "<note>"` then ` (bars a, b, c)` when bars is non-empty, then `.`
2. per earlier decision: ` Earlier decision: <choice> at <time> - reason: <rationale>.`
3. ` Supersedes candidate <12-char hash>` then ` (<choice> - reason: <rationale>)` when decided, then `.`

Errors: a damaged annotation adds the note "task <key>: an annotation could not be read (<code>)". Stores nothing.
