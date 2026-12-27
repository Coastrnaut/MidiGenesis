# Data model: MG-4143

No stored data. The one table this feature changes, the command line's refusal-code table:

| Refusal code | Exit | Meaning |
|---|---|---|
| chart.extract.request, .lane, .policy, .section | 2 | unchanged entries |
| chart.replace.lane, chart.lock.lane, chart.lock.selector | 2 | unchanged entries |
| chart.write.dialect, chart.write.lane | 2 | new entries: a dialect or lane that matches nothing |
| chart.replace.dialect | 2 | new code and entry |
| chart.morph.strategy_name | 2 | new code and entry |
| chart.extract.unreadable | 4 | new code and entry: a file that is no chart |
| every other code | 5 | a rule refused a well-formed, correctly named call |

The table applies to chart-extract, chart-replace, chart-write, chart-morph and occurrences lock/list (lane and
selector codes). Option-level refusals in the command line (track names, occurrences file inputs) set their exit
directly, by the same meanings.
