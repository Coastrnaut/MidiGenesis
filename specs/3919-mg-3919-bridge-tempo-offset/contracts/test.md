# Contract: template tempo check cases

| Test | Argument | Pass when |
|------|----------|-----------|
| `backlog.cap_0211.ac02_template_keeps_tempo_ramp` | none | unchanged: prints `template_tempo_check: OK` |
| `backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl` | `bridge` | prints `template_tempo_check bridge: OK`; the placed bridge has 84 BPM from bar 13 beat 3 and 100 from bar 16; 100 BPM before; the closing verse at 100; the planted `absolute-tick` map refused; a song without tempo changes keeps one point; the source map unchanged |
