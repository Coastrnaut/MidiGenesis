# Contract: window attempt state (MG-3020)

```text
enum class WindowAttemptState { Accepted, Attempted, NeverAttempted, Unknown };
std::string_view windowAttemptStateName(WindowAttemptState);   // accepted | attempted | never_attempted | unknown
inline const std::vector<RequestRecord> kNoRequestLog;         // "no log given"; an empty log says that nothing was sent
std::string windowClass(const WindowReport& w, const std::vector<RequestRecord>& requests = kNoRequestLog);
std::optional<int> WindowAttempt::requestsSent;                // requests of the attempt that left; empty = not known
struct WindowState { WindowAttemptState state; std::string notSentReason; };
WindowState windowAttemptState(const WindowReport& w, const std::vector<RequestRecord>& requests = kNoRequestLog, const TimeStop* timeStop = nullptr);
Json windowOutcomesJson(const std::vector<WindowReport>& windows, const std::vector<RequestRecord>& requests = kNoRequestLog,
                        const TimeStop* timeStop = nullptr);
```

Every accepted or attempted entry has `source_response`; without a request record of the window it says `recorded: false`, and
an offline window names `offline_engine`. A never-attempted entry has `not_sent_reason` and no source, an unknown one neither.
A product path that composes with an AI service passes its request log; without one the source reads `recorded: false`.
Class: `not_sent` only when nothing left, `stopped_after_sending` when a request had left before the stop, `unknown` with the state unknown.
Other existing fields (window,
index, route, status, class, attempts, tool_calls, stopped_at_tool_limit, notes_added) keep their values.

## Shown to a person (FR-007, FR-008)

```text
parts: 12 accepted, 1 attempted, 5 never attempted
attempted: Lead, bars 1-8: REASON
never attempted: Bass, bars 9-16: REASON
unknown: Lead, bars 9-16: it isn't recorded whether a request was sent (CODE)      # and ", N unknown" in the first line, only when there are any
```

`midigenesis_ws compose --json` and `song.compose_draft` return `windows` from `windowOutcomesJson`. Parts already listed under a time stop or a
cancel are counted but not listed again. `song.compose_draft` takes `time_limit_seconds` (1 to 604800), as `compose --time-limit`.
