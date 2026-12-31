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
an offline window names `offline_engine`. A never-attempted entry has `not_sent_reason` and no source. Existing fields (window,
index, route, status, class, attempts, tool_calls, stopped_at_tool_limit, notes_added) keep their values.

## Shown to a person (FR-007, FR-008)

```text
parts: 12 accepted, 1 attempted, 5 never attempted
attempted: Lead, bars 1-8: REASON
never attempted: Bass, bars 9-16: REASON
```

`midigenesis_ws compose --json` and `song.compose_draft` return `windows` from `windowOutcomesJson`. Parts already listed under a time stop or a
cancel are counted but not listed again. `song.compose_draft` takes `time_limit_seconds` (1 to 604800), as `compose --time-limit`.
