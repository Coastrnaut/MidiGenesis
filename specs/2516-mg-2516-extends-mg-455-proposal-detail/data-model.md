# Data model: MG-2516

## SummaryCheck (one per recorded finding, same order)
| field | meaning |
|---|---|
| finding | index into the rationale findings |
| supported | a changed note sounds in the bar (on the track when named) |
| reason | "" when supported; "no note changed in bar N" or "no note changed on track T in bar N" |

## ProposalDetail additions
- `summaryChecks` (vector<SummaryCheck>), `summarySupported` (false only when a summary was recorded and no note
  changed), `unsupportedFindings` (count).
