# Data model: RP-208

| Entity | Fields | Rules |
|---|---|---|
| Table III row | e, f, g, h; printed m8 (L, U); printed m10 (L, U); page | 18 rows, b11 transcription |
| Research value | row; method; L, U, phi (6 dp); implementation (b98 / record function); code sha256; commit | fixed before MG-1129 is read |
| Comparison row | row; MG-1129 L, U; precision; z; diff to printed; diff to research; verdict PASS / FAIL / missing | slip row judged against research |
| Text receipt line | file:line; quoted words (<15); class; verdict | RC1 interval labelled method 10 = finding |

State: reference `fixed` (now) → comparison `waiting MG-1129` → `compared` (verdict per row) → `closed` (SC-003, SC-004).
