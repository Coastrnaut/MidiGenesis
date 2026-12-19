# Data model: MG-1287

## PassageAudition (report)

| Field | Meaning |
|-------|---------|
| side | A or B |
| fromBar, toBar | 1-based inclusive bars as asked |
| startSeconds, endSeconds | passage bounds in the side's own time |
| firstFrame, frames | the slice of the whole render |
| passageBytes | frames x channels x 4 |
| limitBytes | the rendered-audio limit used |
| memoryKnown | false when the platform gave no figures |
| peakMemoryBytes, steadyMemoryBytes | process peak and current private bytes after the render |
| keptBytes | render cache bytes after the audition (0 without a cache) |
| reused | true when the cache held exactly this passage |
| audio | the passage audio (shared, immutable) |
| text | one sentence with the facts |

Validation: fromBar >= 1, toBar >= fromBar, start before the side's render end (`ab.audition.bars`); passageBytes <=
limitBytes (`ab.audition.budget`).
