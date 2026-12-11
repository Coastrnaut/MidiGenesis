# Data model: RP-210

| Entity | Fields | Rules |
|---|---|---|
| Plan rule | study (T1/T2), id, topic, rule text, source (protocol §/A#, ruling ref, b4 default) | one source each |
| Event class | event, class (outcome / operational / missing), basis | fixed before T6 |
| Released file | study, path, sha256, role, release-record line | sha must match the record |
| Figure slot | study, figure id, source file, field, value, note | empty until T6; "not released" allowed |
| RT item | RT-n, question, verdict (PASS/FAIL), citation | all PASS to finalise |

State: plan `draft` → `hashed` (before T6) → reports `shell` → `filled` (after T6) → `RT PASS` → `final`.
