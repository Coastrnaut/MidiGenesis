# Contract: window attempt state (MG-3020)

```text
enum class WindowAttemptState { Accepted, Attempted, NeverAttempted };
std::string_view windowAttemptStateName(WindowAttemptState);   // accepted | attempted | never_attempted
struct WindowState { WindowAttemptState state; std::string notSentReason; };
WindowState windowAttemptState(const WindowReport& w, const TimeStop* timeStop = nullptr);
Json windowOutcomesJson(const std::vector<WindowReport>& windows, const std::vector<RequestRecord>& requests = {},
                        const TimeStop* timeStop = nullptr);
```

Called with only `windows`, `windowOutcomesJson` returns exactly the old entries plus `attempt_state` and (never attempted)
`not_sent_reason`; `source_response` needs `requests` and is written only when it is given. Existing fields (window,
index, route, status, class, attempts, tool_calls, stopped_at_tool_limit, notes_added) keep their values.
