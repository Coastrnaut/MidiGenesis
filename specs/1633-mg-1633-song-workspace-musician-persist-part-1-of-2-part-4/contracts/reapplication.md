# Contract: prepareReapplication

`Result<Reapplication> prepareReapplication(stale, newTracks, readTracks, head, headToken)`; pure, no commit.

| Case | Result |
|------|--------|
| chords, key, meter/tempo, form, existing scope tracks or read tracks changed in the part's bars | `ws.proposal.context_stale`, names the bars |
| the song now has a track of the role of a new track | `ws.proposal.context_stale`, names the track |
| an existing scope track is missing | `ws.proposal.context_stale` |
| an existing scope track is locked | `ws.service.locked` |
| a clash neither the current song nor the first proposal had | `ws.proposal.semantic` |
| protected notes or song data would change | the `regen.*` refusal of the scoped check |
| otherwise | proposal with `baseToken == headToken`; the same notes (start, duration, pitch, velocity, articulation) |

Window: the button "Prepare it on the current song" (`developReapply`) is visible only while the part is out of date, the
project is writable and the call succeeds. Choosing it repeats the call on the current version. History text after Accept:
`Add bass and drums (made on version <number>, placed on version <number>)`, at most 80 characters.

Reasons name tracks by name and the form as "sections": `chords bars 3; sections bars 5; track "Lead" bars 2`.
