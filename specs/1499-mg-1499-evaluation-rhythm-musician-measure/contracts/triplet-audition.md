# Contract: triplet variants audition (MG-1499)

```text
Result<TripletVariants> tripletVariants(const Composition& song, const TripletPassage& passage = {});
Result<TripletAudition> tripletAudition(const Composition& song, const TripletPassage& passage = {}, const RenderOptions& opt = {});
```

- Lead parts: tracks with role Lead; if none, the first track that is not Drums, Percussion, Bass or Pad and not on
  channel 10 with notes. None: `audition.no_lead`.
- Beat: tracks with role Drums or channel 10 with notes in the passage. None: `audition.no_beat`.
- Passage: firstBar >= 0, bars >= 1, firstBar < song bars; bars clipped to the song end. Else `audition.bad_passage`.
- Both variants: tracks copied, notes starting in the passage moved by -start(passage), cut at the passage end; time
  map with the tempo and meter at the passage start.
- Lead variant: lead notes snapped to the nearest eighth-triplet position (beat / 3), ties earlier; collisions drop the
  later note; a note's length is cut at the next lead note's start in the same track.
- Percussion variant: one added track "Triplet percussion" (role Percussion, channel 9 zero-based), key 70, at every
  k x beat/3 in the passage, velocity 90 when k % 3 == 0 else 64, length beat/3.
- Audition: render(lead) + 1 s silence + render(percussion); same sample rate and channels.

Test: `backlog.cap_0163.ac01_triplet_variants_side_by_side` (prints `triplet_audition_check: OK`).
