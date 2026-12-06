# Data model: MG-879

ImportWarning {code, message, track (-1 none), tick (-1 none), value (string; empty for codes before MG-879)}.

| code | track | tick | value | message |
|---|---|---|---|---|
| import.tempo_out_of_range | event track | event tick | `<us> us/quarter (<bpm> BPM)` | tempo outside 10..1000 BPM kept as written |
| import.meter_zero_numerator | event track | event tick | `0/<den>` | numerator 0 imported as 1 |
| import.meter_denominator_out_of_range | event track | event tick | `2^<e>` | denominator exponent above 6 imported as 64 |
| import.too_long | -1 | last event tick | `<bars> bars` | longer than 1024 bars |
