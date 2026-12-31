# Contract: window attempt state (MG-3020)

```text
enum class WindowAttemptState { Accepted, Attempted, NeverAttempted };
std::string_view windowAttemptStateName(WindowAttemptState);   // accepted | attempted | never_attempted
struct WindowState { WindowAttemptState state; std::string notSentReason; };
WindowState windowAttemptState(const WindowReport& w, const std::vector<RequestRecord>& requests = {}, const TimeStop* timeStop = nullptr);
Json windowOutcomesJson(const std::vector<WindowReport>& windows, const std::vector<RequestRecord>& requests = {},
                        const TimeStop* timeStop = nullptr);
```

Every accepted or attempted entry has `source_response`; without a request record of the window it says `recorded: false`, and
an offline window always names `offline_engine`. Existing fields (window,
index, route, status, class, attempts, tool_calls, stopped_at_tool_limit, notes_added) keep their values.
