# Data model: MG-3827

No new stored data. Shared step, input and report:

| Item | Meaning | Rule |
|---|---|---|
| track | the melody | pitched, not empty |
| name | chord track's name | default `Harmony`; must be free |
| grammar, split | as in the command | `pop`, bars may be split |
| report: first and last bar | bars harmonized | from 0 inside, from 1 in answers |
| report: assumed key | set when the song declares none | named in the answer |
| report: replaced, protected spans, old players | counts and track names | as the command prints |

The candidate has origin `melody.harmonize` and the call's options as its replay text.
