# Contract: grammar fuzz finding identity

| kind | code | name |
|---|---|---|
| exception | mgl.fuzz.exception | the case's production (`harness` for a whole-run harness exception) |
| timeout | mgl.fuzz.timeout | the case's production |
| unbounded | mgl.fuzz.unbounded | the case's production |
| unsanitized | mgl.fuzz.unsanitized | the diagnostic code (the case's production when the fault is raw text, not a diagnostic) |
| roundtrip | mgl.fuzz.roundtrip | the case's production |
| expectation | mgl.fuzz.expectation | the mutation class |
| stability | mgl.fuzz.stability | the variant name |
| disagreement | mgl.fuzz.disagreement | the diagnostic code |

Neither field contains the case number or the seed. Same report schema id; a report without findings is unchanged.
